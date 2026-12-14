#pragma once

#include "Scales.h"
#include <array>

namespace mds
{

struct StepPresetData
{
    float pitch = 0.0f;   // 0..1
    float mod = 96.0f;    // 0..127
    bool gate = true;
    bool slide = false;
    bool accent = false;
    bool skip = false;
};

struct SequencerPreset
{
    const char* name;
    int rateIndex;      // 0:1/4, 1:1/8, 2:1/8T, 3:1/16, 4:1/16T, 5:1/32, 6:1/8D
    float swing;        // 0.50..0.75
    int direction;      // 0:FWD, 1:REV, 2:PEND, 3:RAND, 4:DRUNK
    int startStep;      // 1..16
    int endStep;        // 1..16
    float gateLength;   // 0.05..0.98
    int rootNote;       // 0..11
    int octave;         // -2..+2
    int scaleIndex;     // ScaleType
    int pitchRange;     // 0:1 Oct, 1:2 Oct, 2:3 Oct
    int rowBTarget;     // 0:Vel, 1:CC74, 2:CC1, 3:CC71, 4:CC11, 5:Vel+CC74
    std::array<StepPresetData, 16> steps;
};

inline const std::array<SequencerPreset, 9>& getFactoryPresets()
{
    static const std::array<SequencerPreset, 9> presets {{
        {
            "Equinoxe Matrix",
            3, 0.50f, 0, 1, 16, 0.52f, 0, -1, static_cast<int>(ScaleType::NaturalMinor), 1, 5,
            {{
                { 0.00f, 112, true,  false, true,  false },
                { 0.50f,  84, true,  false, false, false },
                { 0.36f,  92, true,  false, false, false },
                { 0.21f,  78, true,  true,  false, false },
                { 0.00f, 114, true,  false, true,  false },
                { 0.71f,  96, true,  false, false, false },
                { 0.50f, 102, true,  true,  false, false },
                { 0.36f,  80, true,  false, false, false },
                { 0.14f, 108, true,  false, true,  false },
                { 0.50f,  88, true,  false, false, false },
                { 0.64f,  98, true,  true,  false, false },
                { 0.36f,  82, true,  false, false, false },
                { 0.00f, 116, true,  false, true,  false },
                { 0.29f,  86, true,  false, false, false },
                { 0.50f,  94, true,  false, false, false },
                { 0.21f,  74, true,  false, false, false }
            }}
        },
        {
            "Berlin School 16",
            3, 0.50f, 0, 1, 16, 0.55f, 0, -1, static_cast<int>(ScaleType::NaturalMinor), 1, 5,
            {{
                { 0.00f, 108, true,  false, true,  false },
                { 0.50f,  78, true,  false, false, false },
                { 0.36f,  86, true,  false, false, false },
                { 0.21f,  72, true,  false, false, false },
                { 0.00f, 104, true,  false, true,  false },
                { 0.64f,  84, true,  true,  false, false },
                { 0.50f,  92, true,  false, false, false },
                { 0.36f,  74, true,  false, false, false },
                { 0.00f, 110, true,  false, true,  false },
                { 0.71f,  88, true,  false, false, false },
                { 0.50f,  96, true,  false, false, false },
                { 0.29f,  76, true,  false, false, false },
                { 0.14f,  98, true,  true,  false, false },
                { 0.50f,  82, true,  false, false, false },
                { 0.36f,  90, true,  false, false, false },
                { 0.21f,  70, true,  false, false, false }
            }}
        },
        {
            "Acid 303 Bass",
            3, 0.54f, 0, 1, 16, 0.45f, 9, -2, static_cast<int>(ScaleType::Phrygian), 1, 5,
            {{
                { 0.00f, 120, true,  false, true,  false },
                { 0.00f,  75, true,  true,  false, false },
                { 0.50f, 112, true,  false, true,  false },
                { 0.07f,  70, false, false, false, false },
                { 0.00f,  92, true,  false, false, false },
                { 0.14f, 115, true,  true,  true,  false },
                { 0.50f,  85, true,  false, false, false },
                { 0.00f,  68, true,  false, false, false },
                { 0.29f, 118, true,  true,  true,  false },
                { 0.00f,  78, true,  false, false, false },
                { 0.07f,  84, true,  false, false, false },
                { 0.00f,  64, false, false, false, false },
                { 0.50f, 122, true,  true,  true,  false },
                { 0.57f,  94, true,  false, false, false },
                { 0.29f,  88, true,  false, false, false },
                { 0.00f,  72, true,  false, false, false }
            }}
        },
        {
            "Moog 960 7-Step",
            3, 0.50f, 0, 1, 7, 0.62f, 2, -1, static_cast<int>(ScaleType::Dorian), 1, 0,
            {{
                { 0.00f, 115, true,  false, true,  false },
                { 0.29f,  86, true,  false, false, false },
                { 0.50f,  98, true,  true,  false, false },
                { 0.71f, 108, true,  false, true,  false },
                { 0.43f,  82, true,  false, false, false },
                { 0.21f,  90, true,  false, false, false },
                { 0.57f, 102, true,  false, false, false },
                { 0.00f,  80, true,  false, false, true  },
                { 0.00f,  80, true,  false, false, true  },
                { 0.00f,  80, true,  false, false, true  },
                { 0.00f,  80, true,  false, false, true  },
                { 0.00f,  80, true,  false, false, true  },
                { 0.00f,  80, true,  false, false, true  },
                { 0.00f,  80, true,  false, false, true  },
                { 0.00f,  80, true,  false, false, true  },
                { 0.00f,  80, true,  false, false, true  }
            }}
        },
        {
            "Ambient Pentatonic",
            1, 0.50f, 2, 1, 12, 0.80f, 5, 0, static_cast<int>(ScaleType::PentatonicMajor), 2, 1,
            {{
                { 0.00f,  70, true,  false, false, false },
                { 0.30f,  82, true,  true,  false, false },
                { 0.50f,  94, true,  false, false, false },
                { 0.70f, 104, true,  false, true,  false },
                { 0.40f,  76, false, false, false, false },
                { 0.60f,  88, true,  true,  false, false },
                { 0.80f, 110, true,  false, false, false },
                { 0.50f,  84, true,  false, false, false },
                { 0.20f,  72, true,  false, false, false },
                { 0.90f, 118, true,  false, true,  false },
                { 0.40f,  80, false, false, false, false },
                { 0.60f,  92, true,  false, false, false },
                { 0.00f,  64, true,  false, false, true  },
                { 0.00f,  64, true,  false, false, true  },
                { 0.00f,  64, true,  false, false, true  },
                { 0.00f,  64, true,  false, false, true  }
            }}
        },
        {
            "Hypnotic Techno",
            3, 0.56f, 0, 1, 16, 0.42f, 7, -1, static_cast<int>(ScaleType::PentatonicMinor), 1, 5,
            {{
                { 0.00f, 118, true,  false, true,  false },
                { 0.00f,  68, true,  false, false, false },
                { 0.40f,  95, true,  false, false, false },
                { 0.00f,  65, false, false, false, false },
                { 0.20f, 110, true,  true,  true,  false },
                { 0.50f,  84, true,  false, false, false },
                { 0.00f,  72, true,  false, false, false },
                { 0.60f,  96, true,  false, false, false },
                { 0.00f, 120, true,  false, true,  false },
                { 0.30f,  78, true,  false, false, false },
                { 0.00f,  66, false, false, false, false },
                { 0.70f, 108, true,  true,  false, false },
                { 0.50f,  92, true,  false, false, false },
                { 0.20f,  80, true,  false, false, false },
                { 0.80f, 114, true,  false, true,  false },
                { 0.10f,  70, true,  false, false, false }
            }}
        },
        {
            "Arp Cascade",
            5, 0.50f, 2, 1, 8, 0.65f, 4, 0, static_cast<int>(ScaleType::HarmonicMinor), 2, 0,
            {{
                { 0.00f, 110, true,  false, true,  false },
                { 0.14f,  84, true,  false, false, false },
                { 0.29f,  92, true,  false, false, false },
                { 0.43f,  98, true,  false, false, false },
                { 0.57f, 106, true,  false, true,  false },
                { 0.71f,  94, true,  false, false, false },
                { 0.86f, 102, true,  false, false, false },
                { 1.00f, 118, true,  false, true,  false },
                { 0.00f,  80, true,  false, false, true  },
                { 0.00f,  80, true,  false, false, true  },
                { 0.00f,  80, true,  false, false, true  },
                { 0.00f,  80, true,  false, false, true  },
                { 0.00f,  80, true,  false, false, true  },
                { 0.00f,  80, true,  false, false, true  },
                { 0.00f,  80, true,  false, false, true  },
                { 0.00f,  80, true,  false, false, true  }
            }}
        },
        {
            "West Coast Buchla",
            3, 0.58f, 4, 1, 16, 0.38f, 0, 0, static_cast<int>(ScaleType::Hirajoshi), 2, 2,
            {{
                { 0.00f, 105, true,  false, true,  false },
                { 0.60f,  74, true,  true,  false, false },
                { 0.20f,  92, true,  false, false, false },
                { 0.80f, 112, true,  false, true,  false },
                { 0.40f,  68, false, false, false, false },
                { 0.70f,  88, true,  false, false, false },
                { 0.10f,  96, true,  true,  false, false },
                { 0.90f, 120, true,  false, true,  false },
                { 0.30f,  78, true,  false, false, false },
                { 0.50f,  84, true,  false, false, false },
                { 0.00f,  65, false, false, false, false },
                { 0.65f, 104, true,  true,  false, false },
                { 0.25f,  90, true,  false, false, false },
                { 0.75f, 114, true,  false, true,  false },
                { 0.45f,  72, true,  false, false, false },
                { 0.85f,  98, true,  false, false, false }
            }}
        },
        {
            "Init Pulse",
            3, 0.50f, 0, 1, 16, 0.55f, 0, 0, static_cast<int>(ScaleType::Chromatic), 1, 0,
            {{
                { 0.00f, 100, true, false, false, false },
                { 0.00f, 100, true, false, false, false },
                { 0.00f, 100, true, false, false, false },
                { 0.00f, 100, true, false, false, false },
                { 0.00f, 100, true, false, false, false },
                { 0.00f, 100, true, false, false, false },
                { 0.00f, 100, true, false, false, false },
                { 0.00f, 100, true, false, false, false },
                { 0.00f, 100, true, false, false, false },
                { 0.00f, 100, true, false, false, false },
                { 0.00f, 100, true, false, false, false },
                { 0.00f, 100, true, false, false, false },
                { 0.00f, 100, true, false, false, false },
                { 0.00f, 100, true, false, false, false },
                { 0.00f, 100, true, false, false, false },
                { 0.00f, 100, true, false, false, false }
            }}
        }
    }};

    return presets;
}

inline const SequencerPreset& getInitPreset()
{
    return getFactoryPresets().back();
}

} // namespace mds
