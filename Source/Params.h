// プラグインのつまみ（= JUNE-21 / alpha Juno の音色データの項目）の一覧。
// id は june-21-mini.html の項目名と同じ。順番は AlphaJEngine.h の PIdx と同じ。
#pragma once
#include <string>
#include <vector>
#include "AlphaJEngine.h"
namespace aj {
struct PDef { PIdx idx; const char* id; const char* label; const char* group; int max; std::vector<std::string> choices; int def; };
inline const std::vector<PDef>& defs() {
    static const std::vector<PDef> d = {
        {LFORATE, "lforate", "RATE", "LFO", 127, {}, 40}, {LFODELY, "lfodely", "DELAY", "LFO", 127, {}, 0},
        {DCOLFO, "dcolfo", "TO DCO", "LFO", 127, {}, 0}, {VCFLFO, "vcflfo", "TO VCF", "LFO", 127, {}, 0},
        {DCORNG, "dcorng", "RANGE", "DCO", 3, {"4'", "8'", "16'", "32'"}, 1}, {SAW, "saw", "SAW", "DCO", 5, {"OFF", "1", "2", "3", "4", "5"}, 1},
        {PULSE, "pulse", "PULSE", "DCO", 3, {"OFF", "1", "2", "3"}, 0}, {PWPWM, "pwpwm", "PW / PWM", "DCO", 127, {}, 60},
        {PWMRATE, "pwmrate", "PWM RATE", "DCO", 127, {}, 0}, {SUB, "sub", "SUB SHAPE", "DCO", 5, {"1", "2", "3", "4", "5", "6"}, 0},
        {SUBLEVL, "sublevl", "SUB", "DCO", 3, {"0", "1", "2", "3"}, 0}, {NOISLVL, "noislvl", "NOISE", "DCO", 3, {"0", "1", "2", "3"}, 0},
        {DCOENV, "dcoenv", "ENV DIR", "DCO", 3, {"NORM", "INV", "D-NORM", "D-INV"}, 0}, {DCOENVD, "dcoenvd", "ENV AMT", "DCO", 127, {}, 0},
        {HPF, "hpf", "HPF", "VCF", 3, {"0", "1", "2", "3"}, 1}, {VCFFREQ, "vcffreq", "FREQ", "VCF", 127, {}, 80},
        {VCFRESO, "vcfreso", "RES", "VCF", 127, {}, 30}, {VCFENVD, "vcfenvd", "ENV AMT", "VCF", 127, {}, 50},
        {VCFENV, "vcfenv", "ENV DIR", "VCF", 3, {"NORM", "INV", "D-NORM", "DYN"}, 0}, {VCFKYBD, "vcfkybd", "KEY FOLLOW", "VCF", 15, {}, 8},
        {ENVT1, "envt1", "T1", "ENV", 127, {}, 10}, {ENVL1, "envl1", "L1", "ENV", 127, {}, 127}, {ENVT2, "envt2", "T2", "ENV", 127, {}, 50},
        {ENVL2, "envl2", "L2", "ENV", 127, {}, 80}, {ENVT3, "envt3", "T3", "ENV", 127, {}, 40}, {ENVL3, "envl3", "L3", "ENV", 127, {}, 60},
        {ENVT4, "envt4", "T4 (RELEASE)", "ENV", 127, {}, 50},
        {VCALEVL, "vcalevl", "LEVEL", "VCA / CHORUS", 127, {}, 90}, {VCAENV, "vcaenv", "VCA", "VCA / CHORUS", 3, {"ENV", "GATE", "ENV-D", "GATE-D"}, 0},
        {CHORUS, "chorus", "CHORUS", "VCA / CHORUS", 1, {"OFF", "ON"}, 1}, {CRS, "crs", "CHORUS RATE", "VCA / CHORUS", 127, {}, 30},
    };
    return d;
}
}  // namespace aj
