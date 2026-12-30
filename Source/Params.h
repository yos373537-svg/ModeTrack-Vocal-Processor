// Fuente única de todos los controles numéricos: la interfaz, el motor y los presets usan esta tabla.
#pragma once
struct Num { const char* id; const char* name; float lo, hi, def, step; const char* unit; };
static const Num numbers[] = {
    { "retune", "Retune Speed", 0, 100, 15, 1, "" },      { "flex", "Flex-Tune", 0, 100, 20, 1, "" },
    { "humanize", "Humanize", 0, 100, 30, 1, "" },        { "formant", "Formant", -4, 4, 0, 0.1f, "" },
    { "transpose", "Transpose", -12, 12, 0, 1, "" },      { "detune", "Detune", -50, 50, 0, 1, "" },
    { "mix", "Mix", 0, 100, 100, 1, "%" },                { "hmix", "Harmony Mix", 0, 100, 100, 1, "%" },
    { "ingain", "Input", -24, 24, 0, 0.1f, "" },          { "outgain", "Output", -24, 24, 0, 0.1f, "" },
    { "pitchsemi", "Pitch Semitones", -12, 12, 0, 1, "st" }, { "pitchfine", "Pitch Fine", -100, 100, 0, 1, "ct" },
    { "throat", "Throat Length", -4, 4, 0, 0.1f, "st" },  { "air", "Breath Air", 0, 100, 25, 1, "%" },
    { "drive", "Tube Drive", 0, 100, 30, 1, "%" },        { "tubemix", "Tube Mix", 0, 100, 100, 1, "%" },
    { "size", "Reverb Size", 0, 100, 50, 1, "%" },        { "damp", "Reverb Damping", 0, 100, 50, 1, "%" },
    { "revmix", "Reverb Mix", 0, 100, 20, 1, "%" },       { "time", "Delay Time", 20, 1500, 300, 1, "ms" },
    { "feedback", "Delay Feedback", 0, 90, 30, 1, "%" },  { "delaymix", "Delay Mix", 0, 100, 25, 1, "%" },
    { "rate", "Chorus Rate", 0.1f, 5, 1, 0.1f, "Hz" },    { "depth", "Chorus Depth", 0, 100, 30, 1, "%" },
    { "chorusmix", "Chorus Mix", 0, 100, 35, 1, "%" },    { "low", "EQ Low", -12, 12, 0, 0.1f, "dB" },
    { "mid", "EQ Mid", -12, 12, 0, 0.1f, "dB" },          { "high", "EQ High", -12, 12, 0, 0.1f, "dB" },
    { "thresh", "Comp Threshold", -48, 0, -18, 1, "dB" }, { "ratio", "Comp Ratio", 1, 12, 3, 0.1f, ":1" },
    { "attack", "Comp Attack", 1, 100, 10, 1, "ms" },     { "release", "Comp Release", 20, 600, 120, 1, "ms" },
    { "makeup", "Comp Makeup", 0, 18, 0, 0.1f, "dB" } };

// Módulos del rack: interruptor propio y hasta 5 perillas
struct Module { const char* name; const char* on; const char* knobs[5]; };
static const Module modules[9] = {
    { "Pitch", "pitchon", { "pitchsemi", "pitchfine" } },  { "Throat", "throaton", { "throat" } },
    { "Breath", "breathon", { "air" } },                   { "Tube", "tubeon", { "drive", "tubemix" } },
    { "Reverb", "reverbon", { "size", "damp", "revmix" } }, { "Delay", "delayon", { "time", "feedback", "delaymix" } },
    { "Chorus", "choruson", { "rate", "depth", "chorusmix" } }, { "EQ", "eqon", { "low", "mid", "high" } },
    { "More", "compon", { "thresh", "ratio", "attack", "release", "makeup" } } };
