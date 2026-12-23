#pragma once
// KickGen parameter table. Plain C++ (no JUCE) so the DSP, presets and generator can be tested offline.
// The plugin builds its AudioProcessorValueTreeState from this table, so the order here never matters to saved
// projects: parameters are saved by their string id.

#include <array>
#include <cmath>
#include <string>
#include <vector>

namespace kg
{

enum class PType { Float, Int, Choice, Bool };

enum P : int
{
    // pitch
    pNote, pFine, pFollowMidi, pPitchAmt, pPitchTime, pPitchHold, pSnap,
    // body
    pWave, pPhase, pPunch, pPunchDecay, pSubLevel, pSubDecay,
    // amp
    pAttack, pHold, pDecay, pDecayCurve, pSustain, pRelease, pTrigMode,
    // click
    pClickType, pClickLevel, pClickTone, pClickLength,
    // saturation
    pSatType, pDrive, pSatMix,
    // output
    pLowpass, pHighpass, pVelSens, pLevel, pOutClip,
    NumParams
};

struct ParamSpec
{
    const char* id;
    const char* name;
    PType type;
    float min, max, def;
    float centre;              // value shown at the middle of a knob (0 = linear)
    const char* unit;
    std::vector<std::string> choices;
};

inline const std::vector<std::string>& waveNames()
{
    static const std::vector<std::string> n { "Sine", "Triangle", "Warm", "Hard" };
    return n;
}
inline const std::vector<std::string>& clickNames()
{
    static const std::vector<std::string> n { "Off", "Noise", "Tick", "Beater", "Snap", "Thump" };
    return n;
}
inline const std::vector<std::string>& satNames()
{
    static const std::vector<std::string> n { "Off", "Soft", "Tube", "Tape", "Hard Clip", "Fold", "Overdrive", "Bitcrush" };
    return n;
}
inline const std::vector<std::string>& trigNames()
{
    static const std::vector<std::string> n { "One-shot", "Gate" };
    return n;
}

// MIDI note range the kick can be tuned to: 16.4 Hz to 123.5 Hz, which Logic calls C-1 to B1 (middle C = C3 = MIDI 60).
constexpr int kMinNote = 12;
constexpr int kMaxNote = 47;
// Octave that MIDI keys are folded into when the kick follows MIDI: E0 (41.2 Hz) to D#1 (77.8 Hz), where the
// fundamental of commercial kicks sits (the reference kicks analysed for v1.3 average 65 Hz).
constexpr int kFoldLow = 28;
constexpr int kFoldHigh = 39;

inline const std::array<ParamSpec, NumParams>& specs()
{
    static const std::array<ParamSpec, NumParams> s {{
        { "note",        "Note",         PType::Int,    (float) kMinNote, (float) kMaxNote, 35.0f, 0, "", {} },   // B0 = 61.7 Hz
        { "fine",        "Fine",         PType::Float, -100.0f, 100.0f,   0.0f,   0, "ct", {} },
        { "followMidi",  "Follow MIDI",  PType::Bool,     0.0f,   1.0f,   1.0f,   0, "", {} },
        { "pitchAmt",    "Pitch Amount", PType::Float,    0.0f,  36.0f,  22.0f,   0, "st", {} },
        { "pitchTime",   "Pitch Time",   PType::Float,    2.0f,  60.0f,  11.0f,  12, "ms", {} },
        { "pitchHold",   "Pitch Hold",   PType::Float,    0.0f,  10.0f,   2.0f,   0, "ms", {} },
        { "snap",        "Snap",         PType::Float,    0.0f,   1.0f,   0.3f,   0, "", {} },

        { "wave",        "Wave",         PType::Choice,   0.0f,   3.0f,   0.0f,   0, "", waveNames() },
        { "phase",       "Start Phase",  PType::Float,    0.0f,  90.0f,   0.0f,   0, "deg", {} },
        { "punch",       "Punch",        PType::Float,    0.0f,   1.0f,   0.4f,   0, "", {} },
        { "punchDecay",  "Punch Decay",  PType::Float,    5.0f,  80.0f,  22.0f,  25, "ms", {} },
        { "subLevel",    "Sub",          PType::Float,    0.0f,   1.0f,   0.35f,  0, "", {} },
        { "subDecay",    "Sub Decay",    PType::Float,   30.0f, 3000.0f, 300.0f, 400, "ms", {} },

        { "attack",      "Attack",       PType::Float,    0.0f,  20.0f,   0.0f,   3, "ms", {} },
        { "hold",        "Hold",         PType::Float,    0.0f, 400.0f,  12.0f,  60, "ms", {} },
        { "decay",       "Decay",        PType::Float,   10.0f, 3000.0f, 260.0f, 350, "ms", {} },
        { "decayCurve",  "Decay Curve",  PType::Float,    0.5f,   6.0f,   2.1f,   0, "", {} },
        { "sustain",     "Sustain",      PType::Float,    0.0f,   1.0f,   0.0f,  0, "", {} },
        { "release",     "Release",      PType::Float,    5.0f, 3000.0f,  30.0f, 300, "ms", {} },
        { "trigMode",    "Trigger",      PType::Choice,   0.0f,   1.0f,   0.0f,   0, "", trigNames() },

        { "clickType",   "Click",        PType::Choice,   0.0f,   5.0f,   1.0f,   0, "", clickNames() },
        { "clickLevel",  "Click Level",  PType::Float,    0.0f,   1.0f,   0.12f,  0, "", {} },
        { "clickTone",   "Click Tone",   PType::Float,  300.0f, 16000.0f, 3600.0f, 2500, "Hz", {} },
        { "clickLength", "Click Length", PType::Float,    1.0f,  60.0f,   4.0f,  10, "ms", {} },

        { "satType",     "Saturation",   PType::Choice,   0.0f,   7.0f,   2.0f,   0, "", satNames() },
        { "drive",       "Drive",        PType::Float,    0.0f,  36.0f,   4.0f,   0, "dB", {} },
        { "satMix",      "Sat Mix",      PType::Float,    0.0f,   1.0f,   1.0f,   0, "", {} },

        { "lowpass",     "Low-pass",     PType::Float,  200.0f, 20000.0f, 14000.0f, 3000, "Hz", {} },
        { "highpass",    "High-pass",    PType::Float,   10.0f, 250.0f,  20.0f,  40, "Hz", {} },
        { "velSens",     "Velocity",     PType::Float,    0.0f,   1.0f,   0.5f,   0, "", {} },
        { "level",       "Level",        PType::Float,  -24.0f,  12.0f,   6.0f,   0, "dB", {} },
        { "outClip",     "Clipper",      PType::Bool,     0.0f,   1.0f,   1.0f,   0, "", {} },
    }};
    return s;
}

inline int findParam(const std::string& id)
{
    for (int i = 0; i < NumParams; ++i)
        if (id == specs()[(size_t) i].id) return i;
    return -1;
}

inline float clampParam(int p, float v)
{
    const auto& s = specs()[(size_t) p];
    if (! std::isfinite(v)) v = s.def;
    v = v < s.min ? s.min : (v > s.max ? s.max : v);
    if (s.type != PType::Float) v = std::round(v);
    return v;
}

// One complete kick: a value for every parameter.
struct KickSettings
{
    std::array<float, NumParams> v {};

    KickSettings() { for (int i = 0; i < NumParams; ++i) v[(size_t) i] = specs()[(size_t) i].def; }

    float operator[](int p) const { return v[(size_t) p]; }
    float& operator[](int p)      { return v[(size_t) p]; }
    int   i(int p) const          { return (int) std::lround(v[(size_t) p]); }
    bool  b(int p) const          { return v[(size_t) p] > 0.5f; }

    void set(int p, float x)      { v[(size_t) p] = clampParam(p, x); }
    void sanitise()               { for (int p = 0; p < NumParams; ++p) set(p, v[(size_t) p]); }
};

// ---- pitch helpers -------------------------------------------------------------------------------------------

inline double midiToHz(double note) { return 440.0 * std::pow(2.0, (note - 69.0) / 12.0); }

inline double hzToMidi(double hz) { return 69.0 + 12.0 * std::log2(hz / 440.0); }

// Note names as Logic shows them: middle C (MIDI 60) = C3, so 43.65 Hz (MIDI 29) = F0.
inline std::string noteName(int midi)
{
    static const char* names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    const int pc = ((midi % 12) + 12) % 12;
    const int oct = (midi - pc) / 12 - 2;
    return std::string(names[pc]) + std::to_string(oct);
}

// Fundamental of the kick's tail (where the pitch envelope ends), in Hz, for the set note and fine tune.
inline double fundamentalHz(const KickSettings& k, double midiOffsetSemis = 0.0)
{
    return midiToHz(k[pNote] + k[pFine] / 100.0 + midiOffsetSemis);
}

} // namespace kg
