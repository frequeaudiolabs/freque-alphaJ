// syx（音色ファイル）の読み書き。画面にも音にも依存しない。june-21-mini.html の parseSyx / buildSyx / APR / AJ6 と同じ処理。
// 音色 = 32バイト（alpha Juno 形式）。 1メッセージ=4音（266バイト）、単品は APR 形式、FM-1 の AJ6 形式（新旧2種類）も読める。
#pragma once
#include <array>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <map>
#include <string>
#include <vector>
#include "Params.h"
namespace aj {
using Raw = std::array<uint8_t, 32>;
inline const char* kChars = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 -";
struct Tone {
    Raw r{}; bool aj6 = false;
    std::string name() const { std::string s; for (int i = 0; i < 10; ++i) s += kChars[r[(size_t) (21 + i)] & 63]; return s; }
    void setName(std::string s) {
        s = (s + "          ").substr(0, 10);
        for (int i = 0; i < 10; ++i) { const char* p = std::strchr(kChars, s[(size_t) i]); int c = (p && s[(size_t) i]) ? (int) (p - kChars) : 62; r[(size_t) (21 + i)] = (uint8_t) ((r[(size_t) (21 + i)] & 192) | c); }
    }
};
inline Tone blankTone() { Tone t; t.setName("J-21 Empty"); return t; }

namespace detail {
inline const std::map<std::string, std::vector<int>>& SW() { static const std::map<std::string, std::vector<int>> m = {
    {"chorus", {4}}, {"dcoenv", {5, 6}}, {"vcfenv", {7, 8}}, {"vcaenv", {9, 10}}, {"sub", {11, 12, 13}}, {"saw", {14, 15, 16}}, {"pulse", {17, 18}},
    {"hpf", {19, 20}}, {"dcorng", {21, 22}}, {"sublevl", {23, 24}}, {"noislvl", {25, 26}}}; return m; }
inline const std::map<std::string, int>& B7() { static const std::map<std::string, int> m = {
    {"dcolfo", 3}, {"dcoenvd", 4}, {"pwpwm", 5}, {"pwmrate", 6}, {"vcffreq", 7}, {"vcfreso", 8}, {"vcfenvd", 9}, {"vcflfo", 10}, {"vcalevl", 11}, {"lforate", 12},
    {"lfodely", 13}, {"envt1", 14}, {"envl1", 15}, {"envt2", 16}, {"envl2", 17}, {"envt3", 18}, {"envl3", 19}, {"envt4", 20}}; return m; }
inline const std::map<std::string, std::pair<int, int>>& NB4() { static const std::map<std::string, std::pair<int, int>> m = {
    {"vcfkybd", {0, 0}}, {"dcoaftr", {0, 1}}, {"vcaaftr", {1, 0}}, {"vcfaftr", {1, 1}}, {"dcobnd", {2, 0}}, {"envkybd", {2, 1}}}; return m; }
}  // namespace detail

inline int getK(const Raw& r, const std::string& k) {
    auto& sw = detail::SW(); auto& b7 = detail::B7();
    if (auto it = sw.find(k); it != sw.end()) { int a = 0; for (int i : it->second) a = (a << 1) | (r[(size_t) i] >> 7); return a; }
    if (auto it = b7.find(k); it != b7.end()) return r[(size_t) it->second] & 127;
    if (k == "crs") { int a = 0, j = 0; for (int i : {27, 28, 29, 30}) { a |= ((r[(size_t) i] >> 6) & 3) << (2 * j); ++j; } return a; }
    auto [b, h] = detail::NB4().at(k); return h ? r[(size_t) b] >> 4 : r[(size_t) b] & 15;
}
inline void putK(Raw& r, const std::string& k, int v) {
    auto& sw = detail::SW(); auto& b7 = detail::B7();
    if (auto it = sw.find(k); it != sw.end()) { const auto& L = it->second; for (size_t j = 0; j < L.size(); ++j) { auto& x = r[(size_t) L[j]]; x = (uint8_t) ((x & 127) | (((v >> (L.size() - 1 - j)) & 1) << 7)); } }
    else if (auto it2 = b7.find(k); it2 != b7.end()) { auto& x = r[(size_t) it2->second]; x = (uint8_t) ((x & 128) | (v & 127)); }
    else if (k == "crs") { int j = 0; for (int i : {27, 28, 29, 30}) { auto& x = r[(size_t) i]; x = (uint8_t) ((x & 63) | (((v >> (2 * j)) & 3) << 6)); ++j; } }
    else { auto [b, h] = detail::NB4().at(k); auto& x = r[(size_t) b]; x = (uint8_t) (h ? ((x & 15) | (v << 4)) : ((x & 240) | v)); }
}

// ---- 単品 APR 形式: F0 41 35 0n 23 20 01 <36個> <名前10文字> F7 ----
inline const char* const kAPR[36] = {"dcoenv", "vcfenv", "vcaenv", "pulse", "saw", "sub", "dcorng", "sublevl", "noislvl", "hpf", "chorus", "dcolfo", "dcoenvd", "dcoaftr", "pwpwm", "pwmrate", "vcffreq", "vcfreso", "vcflfo", "vcfenvd", "vcfkybd", "vcfaftr", "vcalevl", "vcaaftr", "lforate", "lfodely", "envt1", "envl1", "envt2", "envl2", "envt3", "envl3", "envt4", "envkybd", "crs", "dcobnd"};
inline bool isApr8(int i) { return i == 13 || i == 20 || i == 21 || i == 23 || i == 33; }   // 配線上は8倍で送る項目
inline Tone aprToTone(const uint8_t* m, size_t len) {
    Tone t; bool any8 = false, all8 = true;
    for (int i : {13, 20, 21, 23, 33}) { const int v = m[7 + i]; if (v > 15) any8 = true; if (v % 8) all8 = false; }
    const int sc = (any8 || all8) ? 8 : 1;
    for (int i = 0; i < 36; ++i) putK(t.r, kAPR[i], isApr8(i) ? (int) std::lround(m[7 + i] / (double) sc) : m[7 + i]);
    if (len >= 54) for (int i = 0; i < 10; ++i) t.r[(size_t) (21 + i)] = (uint8_t) ((t.r[(size_t) (21 + i)] & 192) | (m[43 + i] & 63)); else t.setName("APR Tone");
    return t;
}
inline std::vector<uint8_t> buildApr(const Tone& t) {
    std::vector<uint8_t> o = {0xF0, 0x41, 0x35, 0, 0x23, 0x20, 1};
    for (int i = 0; i < 36; ++i) { int v = getK(t.r, kAPR[i]); o.push_back((uint8_t) (isApr8(i) ? v * 8 : v)); }
    for (int i = 0; i < 10; ++i) o.push_back(t.r[(size_t) (21 + i)] & 63);
    o.push_back(0xF7); return o;
}
// ---- 4音まとめて（266バイト）----
inline std::vector<uint8_t> buildSyx(const std::vector<Tone>& tones) {
    std::vector<uint8_t> out; const size_t n = (tones.size() + 3) / 4 * 4;
    for (size_t g = 0; g < n / 4; ++g) {
        out.insert(out.end(), {0xF0, 0x41, 0x37, 0, 0x23, 0x20, 1, 0, (uint8_t) ((g * 4) & 127)});
        for (size_t t = 0; t < 4; ++t) { const Tone& x = (g * 4 + t < tones.size()) ? tones[g * 4 + t] : blankTone(); for (int i = 0; i < 32; ++i) { out.push_back(x.r[(size_t) i] & 15); out.push_back(x.r[(size_t) i] >> 4); } }
        out.push_back(0xF7);
    }
    return out;
}
// ---- 新しい AJ6 形式（38バイト: F0 7D 41 4A 36 <32個の値> F7）→ alpha Juno 形式 ----
// 値の並びは skiff の ajuno_syx/README.md のとおり。つまみの形が同じものは、値をそのまま入れる。
// 違うのは KEY FLW（0〜127 → 0〜15）だけ。PORTA はこのプラグインに無いので捨てる。
inline Tone aj6v2ToTone(const uint8_t* m) {
    Tone t; t.aj6 = true; int a[32]; for (int i = 0; i < 32; ++i) a[i] = m[5 + i] & 127;
    auto P = [&](const char* k, int v) { putK(t.r, k, v); };
    P("dcorng", a[0]); P("saw", a[1]); P("pulse", a[2]); P("sub", a[3]); P("sublevl", a[4]); P("noislvl", a[5]);
    P("pwpwm", a[6]); P("pwmrate", a[7]); P("dcoenvd", a[8]); P("dcoenv", a[9]);   // a[10] = PORTA（捨てる）
    P("hpf", a[11]); P("vcffreq", a[12]); P("vcfreso", a[13]); P("vcfenvd", a[14]); P("vcfenv", a[15]);
    P("vcfkybd", std::max(0, std::min(15, (int) std::lround(a[16] / 127.0 * 15))));
    P("lforate", a[17]); P("lfodely", a[18]); P("dcolfo", a[19]); P("vcflfo", a[20]);
    P("envt1", a[21]); P("envl1", a[22]); P("envt2", a[23]); P("envl2", a[24]); P("envt3", a[25]); P("envl3", a[26]); P("envt4", a[27]);
    P("vcalevl", a[28]); P("vcaenv", a[29]); P("chorus", a[30]); P("crs", a[31]);
    t.setName("AJ6 Sound"); return t;
}
// ---- FM-1（skiff）の AJ6 形式 → alpha Juno 形式。F0 7D 41 4A 36 <コーラス> <39個> F7 ----
inline int nearIdx(const double* tab, double x, int from = 0) {
    int b = from; double e = 1e9;
    for (int i = from; i < 128; ++i) { const double d = std::abs(std::log((tab[i] + 1e-4) / (x + 1e-4))); if (d < e) { e = d; b = i; } }
    return b;
}
inline Tone aj6ToTone(const uint8_t* m) {
    Tone t; t.aj6 = true; int a[39]; for (int i = 0; i < 39; ++i) a[i] = m[6 + i];
    auto P = [&](const char* k, int v) { putK(t.r, k, v); };
    auto cl = [](double x, int lo, int hi) { return std::max(lo, std::min(hi, (int) std::lround(x))); };
    const int saw = a[0], pulse = a[1], pw = a[2], pwm = a[3], subw = a[4], subl = a[5], noise = a[6], range = a[7], hpf = a[8], cut = a[9], res = a[10], envamt = a[11], key = a[12], pol = a[13], vlfo = a[14], vdyn = a[15], rate = a[16], dly = a[17], vib = a[18];
    auto sec = [](int v) { return .0015 * std::pow(2.0, v * 12.9658 / 127); };
    const int* aT = a + 28; const int* aL = a + 32;
    P("saw", saw); P("pulse", pulse); P("sub", subw); P("hpf", hpf); P("dcorng", 3 - range);
    P("sublevl", subl ? cl(std::log2(subl / 127.0 * .5 * 8), 1, 3) : 0); P("noislvl", noise ? std::max(1, cl(noise / 127.0 * 3, 0, 3)) : 0);
    P("vcffreq", cl((288 + cut * 1712 / 127.0) / 16 - 4.95, 0, 127));
    P("vcfreso", res); P("vcfenvd", cl(envamt * 96 / 127.0, 0, 127)); P("vcfkybd", cl(key / 127.0 * 15, 0, 15));
    P("vcfenv", pol ? 1 : (vdyn >= 32 ? 2 : 0)); P("vcflfo", cl(vlfo * 1.512, 0, 127));
    const double lfoHz = .1 * std::pow(2.0, rate * 8.2288 / 127);
    P("lforate", nearIdx(LR, lfoHz)); P("lfodely", dly ? nearIdx(LD, dly / 127.0 * 3, 1) : 0);
    P("dcolfo", vib ? nearIdx(LV, 2 * (std::pow(2.0, vib * 24 / 127.0 / 16 / 12) - 1), 1) : 0);
    if (pwm > 0) { P("pwmrate", nearIdx(PR, lfoHz, 1)); P("pwpwm", pwm); } else { P("pwmrate", 0); P("pwpwm", pw); }
    const bool up = aL[0] <= aL[1];
    P("envl1", aL[0]); P("envl2", aL[1]); P("envl3", aL[2]);
    P("envt1", nearIdx(T1, sec(aT[0]))); P("envt2", nearIdx(T1, sec(aT[1]))); P("envt3", nearIdx(up ? T4 : T3, sec(aT[2]))); P("envt4", nearIdx(T4, sec(aT[3])));
    P("envkybd", cl(a[35] / 127.0 * 15, 0, 15));
    P("vcaenv", (a[36] ? 1 : 0) + (a[38] >= 32 ? 2 : 0)); P("vcalevl", a[36] ? a[37] : 127);
    P("chorus", m[5] > 0 ? 1 : 0); P("crs", 30);
    t.setName("AJ6 Sound"); return t;
}
// ---- ファイル全体 → 音色の一覧（ファイル名は AJ6 の名前に使う）----
inline std::vector<Tone> parseSyx(const uint8_t* u, size_t n, const std::string& fname = "AJ6") {
    std::vector<Tone> out; std::vector<size_t> ajIdx; size_t i = 0;
    while (i < n) {
        if (u[i] != 0xF0) { ++i; continue; }
        size_t j = i + 1; while (j < n && u[j] != 0xF7) ++j;
        const size_t len = (j < n ? j + 1 : n) - i; const uint8_t* m = u + i;
        if (len == 266 && m[1] == 0x41 && m[2] == 0x37 && m[4] == 0x23 && m[5] == 0x20 && m[6] == 0x01) {
            for (int t = 0; t < 4; ++t) { Tone x; const int o = 9 + t * 64; for (int k = 0; k < 32; ++k) x.r[(size_t) k] = (uint8_t) ((m[o + 2 * k] & 15) | ((m[o + 2 * k + 1] & 15) << 4)); out.push_back(x); }
        } else if (len == 38 && m[1] == 0x7D && m[2] == 0x41 && m[3] == 0x4A && m[4] == 0x36 && m[37] == 0xF7) { ajIdx.push_back(out.size()); out.push_back(aj6v2ToTone(m)); }   // 新しいAJ6（32個の値）
        else if (len == 46 && m[1] == 0x7D && m[2] == 0x41 && m[3] == 0x4A && m[4] == 0x36) { ajIdx.push_back(out.size()); out.push_back(aj6ToTone(m)); }
        else if (len >= 8 && m[1] == 0x41 && m[2] == 0x35 && m[4] == 0x23 && m[5] == 0x20 && m[6] == 0x01 && (len == 44 || len == 54)) out.push_back(aprToTone(m, len));
        i = j + 1;
    }
    std::string b = fname; { auto p = b.rfind('.'); if (p != std::string::npos && (b.substr(p) == ".syx" || b.substr(p) == ".SYX")) b = b.substr(0, p); }
    { size_t k = 0; while (k < b.size() && isdigit((unsigned char) b[k])) ++k; if (k > 0 && k < b.size() && b[k] == '_') b = b.substr(k + 1); }
    std::string nb; for (char c : b) { c = (char) toupper((unsigned char) c); nb += (c && std::strchr(kChars, c)) ? c : ' '; }
    for (size_t k = 0; k < ajIdx.size(); ++k) {
        char num[16]; std::snprintf(num, sizeof num, "%02d", (int) k + 1);
        out[ajIdx[k]].setName(ajIdx.size() > 1 ? (nb.substr(0, 7) + std::string(7 > std::min<size_t>(7, nb.size()) ? 7 - std::min<size_t>(7, nb.size()) : 0, ' ') + " " + num) : nb.substr(0, 10));
    }
    return out;
}
}  // namespace aj
