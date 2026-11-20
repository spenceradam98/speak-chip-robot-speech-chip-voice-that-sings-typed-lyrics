// The parameter table: the single source of truth for the engine, the plugin's
// AudioProcessorValueTreeState, the presets and the editor. The lyrics and the user
// dictionary are not host parameters; they live in the saved state.
#pragma once

namespace sc
{
enum class Kind { Float, Choice, Bool, Int };

struct ParamDef
{
    const char* id;
    const char* name;
    Kind kind;
    float min, max, def;
    float centre;          // value at 12 o'clock for skewed ranges (0 = linear)
    const char* unit;
    const char* choices;   // '|' separated, for Choice
};

// X(enumName, id, display name, kind, min, max, default, centre, unit, choices)
#define SC_PARAMS(X) \
    X (Mode,        "mode",         "Voice Mode",     Choice, 0, 2, 1, 0, "", "Clean|8-bit|4-bit") \
    X (ChipClock,   "chip_clock",   "Chip Clock",     Float,  0.5f, 1.5f, 1, 0, "x", "") \
    X (ChipPitch,   "chip_pitch",   "Chip Pitch",     Choice, 0, 1, 0, 0, "", "Smooth|Stepped") \
    X (Voices,      "voices",       "Voices",         Choice, 0, 1, 0, 0, "", "Mono|Poly") \
    X (Glide,       "glide",        "Glide",          Float,  0, 1000, 80, 150, "ms", "") \
    X (GlideMode,   "glide_mode",   "Glide Mode",     Choice, 0, 1, 0, 0, "", "Legato|Always") \
    X (BendRange,   "bend_range",   "Bend Range",     Int,    0, 24, 2, 0, "st", "") \
    X (Consonants,  "consonants",   "Consonants",     Float,  0.25f, 2, 1, 0, "x", "") \
    X (FitNotes,    "fit_notes",    "Fit to Notes",   Bool,   0, 1, 1, 0, "", "") \
    X (Formant,     "formant",      "Formant",        Float, -12, 12, 0, 0, "st", "") \
    X (Buzz,        "buzz",         "Buzz",           Float,  0, 1, 0.5f, 0, "", "") \
    X (Breath,      "breath",       "Breath",         Float,  0, 1, 0.1f, 0, "", "") \
    X (VibRate,     "vib_rate",     "Vibrato Rate",   Float,  1, 10, 5.5f, 0, "Hz", "") \
    X (VibDepth,    "vib_depth",    "Vibrato Depth",  Float,  0, 100, 15, 0, "ct", "") \
    X (VibDelay,    "vib_delay",    "Vibrato Delay",  Float,  0, 1000, 300, 0, "ms", "") \
    X (Attack,      "attack",       "Attack",         Float,  1, 200, 5, 20, "ms", "") \
    X (Release,     "release",      "Release",        Float,  10, 2000, 120, 200, "ms", "") \
    X (VelSens,     "vel_sens",     "Velocity",       Float,  0, 1, 0.5f, 0, "", "") \
    X (Tone,        "tone",         "Tone",           Float,  0, 1, 0.75f, 0, "", "") \
    X (Output,      "output",       "Output",         Float, -24, 12, 0, 0, "dB", "") \
    X (LoopLyrics,  "loop_lyrics",  "Loop Lyrics",    Bool,   0, 1, 1, 0, "", "") \
    X (RestartPlay, "restart_play", "Restart on Play",Bool,   0, 1, 1, 0, "", "")

enum P : int
{
#define SC_ENUM(e, ...) e,
    SC_PARAMS (SC_ENUM)
#undef SC_ENUM
    NumParams
};

inline const ParamDef* paramDefs()
{
#define SC_DEF(e, id, name, kind, mn, mx, df, ct, unit, ch) ParamDef { id, name, Kind::kind, (float) (mn), (float) (mx), (float) (df), (float) (ct), unit, ch },
    static const ParamDef defs[NumParams] = { SC_PARAMS (SC_DEF) };
#undef SC_DEF
    return defs;
}

int paramIndex (const char* id);   // index for an id string, or -1
} // namespace sc
