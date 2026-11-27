// =============================================================================
//  GRIMY DRUMS - parameter table (framework independent)
// =============================================================================
#pragma once
#include "DSP/GrimyEngine.h"
#include <cstring>

namespace grimy
{
enum class PType { Float, Bool, Choice };

struct ParamDef
{
    const char* id;
    const char* name;
    PType type;
    float min, max, def;
    float centre;          // skew midpoint (0 = linear)
    const char* unit;
    const char* choices;   // "A|B|C" for choice params
    const char* shortName; // label on the UI knob
};

enum P : int
{
    swingOn, swing, swingRes, glueOn, glue, mix, bypass, output,
    inDrive, pitch, wow, bits, rate,
    hpf, lpf, lpfRes, lpfSlope, envCut,
    tAttack, tSustain,
    lsFreq, lsGain, p1Freq, p1Gain, p1Q, p2Freq, p2Gain, p2Q, p3Freq, p3Gain, p3Q, hsFreq, hsGain,
    satType, satDrive, satMix,
    compThr, compRatio, compAtk, compRel, compAuto, compMakeup, compMix, compKey,
    verbType, verbDecay, verbPre, verbHpf, verbLpf, verbMix,
    crackle, hiss, mono, limOn, limDrive,
    NumParams
};

inline const ParamDef* paramDefs()
{
    static const ParamDef d[NumParams] = {
        { "swingOn",  "Swing On",        PType::Bool,   0, 1, 1, 0, "", nullptr, "ON" },
        { "swing",    "Swing",           PType::Float,  50, 75, 50, 0, "%", nullptr, "SWING" },
        { "swingRes", "Swing Grid",      PType::Choice, 0, 1, 0, 0, "", "1/16|1/8", "GRID" },
        { "glueOn",   "Glue On",         PType::Bool,   0, 1, 1, 0, "", nullptr, "ON" },
        { "glue",     "Glue",            PType::Float,  0, 100, 50, 0, "%", nullptr, "GLUE" },
        { "mix",      "Mix",             PType::Float,  0, 100, 100, 0, "%", nullptr, "MIX" },
        { "bypass",   "Bypass",          PType::Bool,   0, 1, 0, 0, "", nullptr, "BYPASS" },
        { "output",   "Output",          PType::Float,  -24, 12, 0, 0, "dB", nullptr, "OUTPUT" },

        { "inDrive",  "Input Drive",     PType::Float,  0, 12, 0, 0, "dB", nullptr, "IN DRIVE" },
        { "pitch",    "Pitch",           PType::Float,  -12, 12, 0, 0, "st", nullptr, "PITCH" },
        { "wow",      "Wow & Flutter",   PType::Float,  0, 3, 0, 0, "%", nullptr, "WOW" },
        { "bits",     "Bit Depth",       PType::Float,  4, 24, 24, 0, "bit", nullptr, "BITS" },
        { "rate",     "Sample Rate",     PType::Float,  4000, 48000, 48000, 18000, "Hz", nullptr, "RATE" },

        { "hpf",      "HPF",             PType::Float,  20, 1000, 20, 120, "Hz", nullptr, "HPF" },
        { "lpf",      "LPF",             PType::Float,  200, 20000, 20000, 3000, "Hz", nullptr, "LPF" },
        { "lpfRes",   "LPF Resonance",   PType::Float,  0, 100, 0, 0, "%", nullptr, "RES" },
        { "lpfSlope", "LPF Slope",       PType::Choice, 0, 1, 0, 0, "", "12 dB|24 dB", "SLOPE" },
        { "envCut",   "Env > Cutoff",    PType::Float,  -100, 100, 0, 0, "%", nullptr, "ENV>CUT" },

        { "tAttack",  "Attack",          PType::Float,  -12, 12, 0, 0, "dB", nullptr, "ATTACK" },
        { "tSustain", "Sustain",         PType::Float,  -24, 12, 0, 0, "dB", nullptr, "SUSTAIN" },

        { "lsFreq",   "Low Shelf Freq",  PType::Float,  20, 500, 80, 100, "Hz", nullptr, "LOW F" },
        { "lsGain",   "Low Shelf Gain",  PType::Float,  -12, 12, 0, 0, "dB", nullptr, "LOW" },
        { "p1Freq",   "Peak 1 Freq",     PType::Float,  30, 1000, 100, 200, "Hz", nullptr, "P1 F" },
        { "p1Gain",   "Peak 1 Gain",     PType::Float,  -12, 12, 0, 0, "dB", nullptr, "P1" },
        { "p1Q",      "Peak 1 Q",        PType::Float,  0.3f, 6, 1, 1.2f, "", nullptr, "P1 Q" },
        { "p2Freq",   "Peak 2 Freq",     PType::Float,  100, 5000, 400, 800, "Hz", nullptr, "P2 F" },
        { "p2Gain",   "Peak 2 Gain",     PType::Float,  -12, 12, 0, 0, "dB", nullptr, "P2" },
        { "p2Q",      "Peak 2 Q",        PType::Float,  0.3f, 6, 1, 1.2f, "", nullptr, "P2 Q" },
        { "p3Freq",   "Peak 3 Freq",     PType::Float,  500, 16000, 2500, 3000, "Hz", nullptr, "P3 F" },
        { "p3Gain",   "Peak 3 Gain",     PType::Float,  -12, 12, 0, 0, "dB", nullptr, "P3" },
        { "p3Q",      "Peak 3 Q",        PType::Float,  0.3f, 6, 1, 1.2f, "", nullptr, "P3 Q" },
        { "hsFreq",   "High Shelf Freq", PType::Float,  2000, 18000, 10000, 8000, "Hz", nullptr, "HIGH F" },
        { "hsGain",   "High Shelf Gain", PType::Float,  -12, 12, 0, 0, "dB", nullptr, "HIGH" },

        { "satType",  "Saturation Type", PType::Choice, 0, 2, 0, 0, "", "Tape|Soft Clip|Amp", "SAT TYPE" },
        { "satDrive", "Saturation Drive",PType::Float,  0, 18, 0, 0, "dB", nullptr, "SAT DRV" },
        { "satMix",   "Saturation Mix",  PType::Float,  0, 100, 100, 0, "%", nullptr, "SAT MIX" },

        { "compThr",  "Comp Threshold",  PType::Float,  -40, 0, 0, 0, "dB", nullptr, "THRESH" },
        { "compRatio","Comp Ratio",      PType::Float,  1, 20, 1, 4, ":1", nullptr, "RATIO" },
        { "compAtk",  "Comp Attack",     PType::Float,  0.1f, 100, 10, 10, "ms", nullptr, "ATTACK" },
        { "compRel",  "Comp Release",    PType::Float,  10, 1000, 100, 150, "ms", nullptr, "RELEASE" },
        { "compAuto", "Comp Auto Release",PType::Bool,  0, 1, 0, 0, "", nullptr, "AUTO REL" },
        { "compMakeup","Comp Makeup",    PType::Float,  0, 18, 0, 0, "dB", nullptr, "MAKEUP" },
        { "compMix",  "Comp Parallel Mix",PType::Float, 0, 100, 100, 0, "%", nullptr, "PAR MIX" },
        { "compKey",  "Comp Key LPF",    PType::Float,  40, 20000, 20000, 1000, "Hz", nullptr, "KEY LPF" },

        { "verbType", "Reverb Type",     PType::Choice, 0, 2, 0, 0, "", "Room|Plate|Spring", "VERB TYPE" },
        { "verbDecay","Reverb Decay",    PType::Float,  0.1f, 4, 0.5f, 0.8f, "s", nullptr, "DECAY" },
        { "verbPre",  "Reverb Pre-delay",PType::Float,  0, 100, 10, 0, "ms", nullptr, "PRE-DLY" },
        { "verbHpf",  "Reverb HPF",      PType::Float,  20, 1000, 150, 200, "Hz", nullptr, "VERB HPF" },
        { "verbLpf",  "Reverb LPF",      PType::Float,  1000, 20000, 8000, 5000, "Hz", nullptr, "VERB LPF" },
        { "verbMix",  "Reverb Mix",      PType::Float,  0, 50, 0, 0, "%", nullptr, "VERB MIX" },

        { "crackle",  "Vinyl Crackle",   PType::Float,  0, 100, 0, 0, "%", nullptr, "CRACKLE" },
        { "hiss",     "Hiss",            PType::Float,  0, 100, 0, 0, "%", nullptr, "HISS" },
        { "mono",     "Mono",            PType::Bool,   0, 1, 0, 0, "", nullptr, "MONO" },
        { "limOn",    "Limiter",         PType::Bool,   0, 1, 0, 0, "", nullptr, "LIMITER" },
        { "limDrive", "Limiter Drive",   PType::Float,  0, 12, 0, 0, "dB", nullptr, "LIM DRV" },
    };
    return d;
}

inline int paramIndex (const char* id)
{
    const auto* d = paramDefs();
    for (int i = 0; i < NumParams; ++i)
        if (std::strcmp (d[i].id, id) == 0) return i;
    return -1;
}

// Real-unit values (indexed by P) -> engine settings
inline void valuesToEngine (const float* v, EngineParams& e)
{
    e.swingOn   = v[swingOn] > 0.5f;
    e.swing     = v[swing] * 0.01f;
    e.swingRes  = (int) v[swingRes];
    e.glueOn    = v[glueOn] > 0.5f;
    e.glue      = v[glue] * 0.01f;
    e.mix       = v[mix] * 0.01f;
    e.outDb     = v[output];

    e.inDriveDb = v[inDrive];
    e.pitchSemi = v[pitch];
    e.wowPercent= v[wow];
    e.bits      = v[bits];
    e.rateHz    = v[rate];

    e.hpfHz     = v[hpf];
    e.lpfHz     = v[lpf];
    e.lpfRes    = v[lpfRes] * 0.01f;
    e.lpfSlope  = (int) v[lpfSlope];
    e.envToCutoff = v[envCut] * 0.01f;

    e.attackDb  = v[tAttack];
    e.sustainDb = v[tSustain];

    e.lsFreq = v[lsFreq]; e.lsGain = v[lsGain];
    e.p1Freq = v[p1Freq]; e.p1Gain = v[p1Gain]; e.p1Q = v[p1Q];
    e.p2Freq = v[p2Freq]; e.p2Gain = v[p2Gain]; e.p2Q = v[p2Q];
    e.p3Freq = v[p3Freq]; e.p3Gain = v[p3Gain]; e.p3Q = v[p3Q];
    e.hsFreq = v[hsFreq]; e.hsGain = v[hsGain];

    e.satType    = (int) v[satType];
    e.satDriveDb = v[satDrive];
    e.satMix     = v[satMix] * 0.01f;

    e.thresholdDb = v[compThr];
    e.ratio       = v[compRatio];
    e.attackMs    = v[compAtk];
    e.releaseMs   = v[compRel];
    e.autoRelease = v[compAuto] > 0.5f;
    e.makeupDb    = v[compMakeup];
    e.compMix     = v[compMix] * 0.01f;
    e.keyHz       = v[compKey];

    e.verbType  = (int) v[verbType];
    e.verbDecay = v[verbDecay];
    e.verbPreMs = v[verbPre];
    e.verbHpf   = v[verbHpf];
    e.verbLpf   = v[verbLpf];
    e.verbMix   = v[verbMix] * 0.01f;

    e.crackle   = v[crackle] * 0.01f;
    e.hiss      = v[hiss] * 0.01f;
    e.mono      = v[mono] > 0.5f;
    e.limiterOn = v[limOn] > 0.5f;
    e.limDriveDb= v[limDrive];
}
} // namespace grimy
