// The parameter table: the single source of truth for the engine, the plugin's
// AudioProcessorValueTreeState, the presets and the editor.
#pragma once

namespace tr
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
#define TR_PARAMS(X) \
    X (Hardness,    "hardness",     "Tine Hardness",   Float,  0, 1, 0.35f, 0, "", "") \
    X (Pickup,      "pickup",       "Pickup Position", Float,  0, 1, 0.4f, 0, "pickup", "") \
    X (Bark,        "bark",         "Bark",            Float,  0, 1, 0.5f, 0, "", "") \
    X (Decay,       "decay",        "Decay",           Float,  0.5f, 20, 5, 4, "s", "") \
    X (Release,     "release",      "Release",         Float,  10, 3000, 280, 300, "ms", "") \
    X (TremRate,    "trem_rate",    "Tremolo Rate",    Float,  0.1f, 12, 4.2f, 3, "rate", "") \
    X (TremDepth,   "trem_depth",   "Tremolo Depth",   Float,  0, 1, 0.3f, 0, "", "") \
    X (TremMode,    "trem_mode",    "Tremolo Mode",    Choice, 0, 1, 0, 0, "", "Stereo Pan|Mono") \
    X (AmpDrive,    "amp_drive",    "Amp Drive",       Float,  0, 1, 0.2f, 0, "", "") \
    X (Tone,        "tone",         "Tone",            Float,  1500, 18000, 7000, 6000, "Hz", "") \
    X (Width,       "width",        "Stereo Width",    Float,  0, 1, 0.6f, 0, "", "") \
    X (Stretch,     "stretch",      "Tuning Stretch",  Float,  0, 8, 2, 0, "ctoct", "") \
    X (BendRange,   "bend_range",   "Bend Range",      Int,    0, 12, 2, 0, "st", "") \
    X (Output,      "output",       "Output",          Float, -24, 12, 0, 0, "dB", "")

enum P : int
{
#define TR_ENUM(e, ...) e,
    TR_PARAMS (TR_ENUM)
#undef TR_ENUM
    NumParams
};

inline const ParamDef* paramDefs()
{
#define TR_DEF(e, id, name, kind, mn, mx, df, ct, unit, ch) ParamDef { id, name, Kind::kind, (float) (mn), (float) (mx), (float) (df), (float) (ct), unit, ch },
    static const ParamDef defs[NumParams] = { TR_PARAMS (TR_DEF) };
#undef TR_DEF
    return defs;
}

int paramIndex (const char* id);   // index for an id string, or -1
} // namespace tr
