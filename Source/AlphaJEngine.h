// Freque-alphaJ の音を作る部分。
// june-21-mini.html（= JUNE-21 を元にした単一HTML版）の音作りを、C++に写したもの。
//   * フィルター(moogvcf + reson)は Csound の式のまま。
//   * ブラウザの部品（発振器・BiquadFilter・DelayNode・DynamicsCompressor・エンベロープの曲線）は、
//     Web Audio の仕様と Chromium/WebKit の実装にあわせて自作した。
// 1つのエンジンは自分の状態だけを持つので、いくつでも同時に動かせる。計算は double。
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <functional>
#include <utility>
#include <vector>
#include "Tables.h"

namespace aj {

// ---- つまみ（音色データの項目）。HTML版の GROUPS と同じ名前・同じ意味・同じ範囲 ----
enum PIdx {
    LFORATE, LFODELY, DCOLFO, VCFLFO,
    DCORNG, SAW, PULSE, PWPWM, PWMRATE, SUB, SUBLEVL, NOISLVL, DCOENV, DCOENVD,
    HPF, VCFFREQ, VCFRESO, VCFENVD, VCFENV, VCFKYBD,
    ENVT1, ENVL1, ENVT2, ENVL2, ENVT3, ENVL3, ENVT4,
    VCALEVL, VCAENV, CHORUS, CRS,
    NPARAM
};
struct Params { std::array<int, NPARAM> v{}; };
inline Params defaultParams() {   // HTML版の最初の値
    Params p; auto& a = p.v;
    a[LFORATE] = 40; a[LFODELY] = 0; a[DCOLFO] = 0; a[VCFLFO] = 0;
    a[DCORNG] = 1; a[SAW] = 1; a[PULSE] = 0; a[PWPWM] = 60; a[PWMRATE] = 0; a[SUB] = 0; a[SUBLEVL] = 0; a[NOISLVL] = 0; a[DCOENV] = 0; a[DCOENVD] = 0;
    a[HPF] = 1; a[VCFFREQ] = 80; a[VCFRESO] = 30; a[VCFENVD] = 50; a[VCFENV] = 0; a[VCFKYBD] = 8;
    a[ENVT1] = 10; a[ENVL1] = 127; a[ENVT2] = 50; a[ENVL2] = 80; a[ENVT3] = 40; a[ENVL3] = 60; a[ENVT4] = 50;
    a[VCALEVL] = 90; a[VCAENV] = 0; a[CHORUS] = 1; a[CRS] = 30;
    return p;
}

// ---- 波形の表（Web Audio の PeriodicWave と同じ作り。高い音ほど倍音を減らして折り返し雑音を防ぐ） ----
struct WaveSet {
    static constexpr int N = 4096;
    int maxN = 0; double scale = 1;
    std::vector<std::vector<float>> r;       // r[k] = 倍音の数が (maxN >> k) の表
    int ranges() const { return (int) r.size(); }
    inline double at(double phase, double freq, double sr) const {
        // 倍音の最大周波数が ナイキスト以下になる、いちばん倍音の多い表を使う
        int k = 0; const double lim = 0.5 * sr / std::max(freq, 1e-3);
        while (k + 1 < ranges() && (double) (maxN >> k) > lim) ++k;
        const auto& t = r[(size_t) k];
        double pos = phase * N; int i = (int) pos; double fr = pos - i; i &= (N - 1);
        return t[(size_t) i] + (t[(size_t) ((i + 1) & (N - 1))] - t[(size_t) i]) * fr;
    }
};
struct WaveBank {
    WaveSet saw, square, p50, p25;
    static void build(WaveSet& w, int maxN, const std::function<void(int, double&, double&)>& coef) {
        w.maxN = maxN; std::vector<double> re((size_t) maxN + 1), im((size_t) maxN + 1);
        for (int n = 1; n <= maxN; ++n) coef(n, re[(size_t) n], im[(size_t) n]);
        std::vector<int> snaps; for (int n = maxN; n >= 1; n >>= 1) snaps.push_back(n);
        w.r.assign(snaps.size(), std::vector<float>((size_t) WaveSet::N));
        std::vector<double> acc(snaps.size());
        double mx = 0;
        for (int i = 0; i < WaveSet::N; ++i) {
            const double th = 2.0 * M_PI * i / WaveSet::N, c1 = std::cos(th), s1 = std::sin(th);
            double c = c1, s = s1, cp = 1, sp = 0, sum = 0; int next = (int) snaps.size() - 1;
            for (int n = 1; n <= maxN; ++n) {
                sum += re[(size_t) n] * c + im[(size_t) n] * s;
                if (next >= 0 && n == snaps[(size_t) next]) { w.r[(size_t) next][(size_t) i] = (float) sum; --next; }
                const double cn = 2 * c1 * c - cp, sn = 2 * c1 * s - sp; cp = c; sp = s; c = cn; s = sn;
            }
            mx = std::max(mx, std::abs((double) w.r[0][(size_t) i]));
        }
        w.scale = mx > 0 ? 1.0 / mx : 1.0;               // PeriodicWave は最大が1になるよう正規化される
        for (auto& t : w.r) for (auto& x : t) x = (float) (x * w.scale);
    }
    WaveBank() {
        build(saw, 1024, [](int n, double&, double& im) { im = ((n & 1) ? 1.0 : -1.0) * 2.0 / (n * M_PI); });
        build(square, 1024, [](int n, double&, double& im) { im = (n & 1) ? 4.0 / (n * M_PI) : 0.0; });
        auto pulse = [](double d) { return [d](int n, double& re, double& im) {
            const double a = 2.0 / (n * M_PI), s = std::sin(n * M_PI * d); re = a * s * std::cos(n * M_PI * d); im = a * s * s; }; };
        build(p50, 63, pulse(0.5)); build(p25, 63, pulse(0.25));
    }
    static const WaveBank& get() { static const WaveBank b; return b; }
};

// ---- JUNE-21 のフィルター（HTML版の vcfCore と同じ式） ----
struct Vcf {
    double s[10] = {0}; int cnt = 0; double kp = 0, pp = 1, c1 = 1, c2 = 0, c3 = 0; bool useR = false;
    inline double step(double x, double p, double kx2, double res, double sr) {
        if (cnt-- <= 0) {
            cnt = 9; const double TP = 2 * M_PI / sr;
            const double fc = std::min(10000.0, std::max(20.0, 100 * std::pow(2.0, p / 12 - 3.2) * kx2)), fcon = 2 * fc / sr;
            kp = 3.6 * fcon - 1.6 * fcon * fcon - 1; pp = (kp + 1) * .5; useR = res > 0;
            if (useR) { const double bw = fc * 8 / res; c3 = std::exp(-bw * TP); const double c3p1 = c3 + 1;
                c2 = 4 * c3 * std::cos(1.25 * fc * TP) / c3p1; c1 = std::sqrt((c3p1 * c3p1 - c2 * c2) * (1 - c3) / c3p1); }
        }
        const double a = s[1], b = s[2], c = s[3], d = s[4];
        const double y1 = (x + s[0]) * pp - kp * a, y2 = (y1 + a) * pp - kp * b, y3 = (y2 + b) * pp - kp * c;
        double y4 = (y3 + c) * pp - kp * d; y4 = y4 - y4 * y4 * y4 / 6;
        s[0] = x; s[1] = y1; s[2] = y2; s[3] = y3; s[4] = y4;
        double r = y4;
        if (useR) { r = c1 * y4 + c2 * s[8] - c3 * s[9]; s[9] = s[8]; s[8] = r; }
        if (r != r) { r = 0; std::fill(std::begin(s), std::end(s), 0.0); }
        return r;
    }
};

// ---- BiquadFilter（Web Audio の仕様どおり）。highpass の Q は dB 単位 ----
struct Biquad {
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void setPeaking(double f, double Q, double gainDb, double sr) {
        const double A = std::pow(10.0, gainDb / 40), w = 2 * M_PI * f / sr, al = std::sin(w) / (2 * Q), co = std::cos(w);
        const double a0 = 1 + al / A; b0 = (1 + al * A) / a0; b1 = -2 * co / a0; b2 = (1 - al * A) / a0; a1 = -2 * co / a0; a2 = (1 - al / A) / a0;
    }
    void setHighpass(double f, double Qdb, double sr) {
        const double w = 2 * M_PI * f / sr, al = std::sin(w) / (2 * std::pow(10.0, Qdb / 20)), co = std::cos(w);
        const double a0 = 1 + al; b0 = (1 + co) / 2 / a0; b1 = -(1 + co) / a0; b2 = (1 + co) / 2 / a0; a1 = -2 * co / a0; a2 = (1 - al) / a0;
    }
    inline double step(double x) { const double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
};

// ---- DynamicsCompressorNode（既定値: -24dB, knee 30, ratio 12, attack .003, release .25）。Chromium/WebKit の処理の移植 ----
struct Compressor {
    static constexpr int kMaxPre = 1024, kDiv = 32;
    double sr = 44100, thDb = -24, kneeDb = 30, ratio = 12, attack = 0.003, release = 0.25, preDelay = 0.006;
    double linTh, kneeThDb, kneeTh, yKneeThDb, slope, k;
    double preBuf[2][kMaxPre] = {{0}}; int wr = 0, rd = 0;
    double detAvg = 0, cgain = 1, maxAtt = -1, scaledDesired = 1;
    int div = 0; double envRate = 1;
    double masterGain = 1, satRelFrames, attackFrames, kA, kB, kC, kD, kE;
    static double dbToLin(double d) { return std::pow(10.0, 0.05 * d); }
    static double linToDb(double x) { return 20 * std::log10(x); }
    double kneeCurve(double x, double kk) const { return x < linTh ? x : linTh + (1 - std::exp(-kk * (x - linTh))) / kk; }
    double saturate(double x, double kk) const {
        if (x < kneeTh) return kneeCurve(x, kk);
        const double xdb = linToDb(x), ydb = yKneeThDb + slope * (xdb - kneeThDb); return dbToLin(ydb);
    }
    double slopeAt(double x, double kk) const {
        if (x < linTh) return 1;
        const double x2 = x * 1.001, xdb = linToDb(x), x2db = linToDb(x2), ydb = linToDb(kneeCurve(x, kk)), y2db = linToDb(kneeCurve(x2, kk));
        return (y2db - ydb) / (x2db - xdb);
    }
    double kAtSlope(double desired) const {
        const double x = dbToLin(thDb + kneeDb); double mn = 0.1, mx = 10000, kk = 5;
        for (int i = 0; i < 15; ++i) { const double sl = slopeAt(x, kk); if (sl < desired) mx = kk; else mn = kk; kk = std::sqrt(mn * mx); }
        return kk;
    }
    void prepare(double sampleRate) {
        sr = sampleRate; linTh = dbToLin(thDb); slope = 1 / ratio; k = kAtSlope(1 / ratio);
        kneeThDb = thDb + kneeDb; kneeTh = dbToLin(kneeThDb); yKneeThDb = linToDb(kneeCurve(kneeTh, k));
        double full = saturate(1.0, k); double mk = std::pow(1 / full, 0.6); masterGain = mk;      // メイクアップゲイン
        attackFrames = std::max(0.001, attack) * sr; satRelFrames = 0.0025 * sr;
        const double rf = sr * release, y1 = rf * 0.09, y2 = rf * 0.16, y3 = rf * 0.42, y4 = rf * 0.98;
        kA = 0.9999999999999998 * y1 + 1.8432219684323923e-16 * y2 - 1.9373394351676423e-16 * y3 + 8.824516011816245e-18 * y4;
        kB = -1.5788320352845888 * y1 + 2.3305837032074286 * y2 - 0.9141194204840429 * y3 + 0.1623677525612032 * y4;
        kC = 0.5334142869106424 * y1 - 1.272736789213631 * y2 + 0.9258856042207512 * y3 - 0.18656310191776226 * y4;
        kD = 0.08783463138207234 * y1 - 0.1694162967925622 * y2 + 0.08588057951595272 * y3 - 0.00429891410546283 * y4;
        kE = -0.042416883008123074 * y1 + 0.1115693827987602 * y2 - 0.09764676325265872 * y3 + 0.028494263462021576 * y4;
        reset();
    }
    void reset() {
        std::memset(preBuf, 0, sizeof preBuf); wr = 0; int pf = std::min((int) (preDelay * sr), kMaxPre - 1);
        rd = (wr + kMaxPre - pf) & (kMaxPre - 1); detAvg = 0; cgain = 1;   // WebKit の reset() と同じ（検出値は0から）
        maxAtt = -1; div = 0; envRate = 1;
    }
    inline void process(double& l, double& r) {
        if (div == 0) {                                   // 32サンプルごとに、目標のゲインと動く速さを決める
            if (std::isnan(detAvg) || std::isinf(detAvg)) detAvg = 1;
            const double desired = detAvg, scaled = std::asin(desired) / (0.5 * M_PI); scaledDesired = scaled;
            const bool releasing = scaled > cgain; double diff = linToDb(cgain / scaled);
            if (releasing) {
                maxAtt = -1; if (std::isnan(diff) || std::isinf(diff)) diff = -1;
                double x = std::min(0.0, std::max(-12.0, diff)); x = 0.25 * (x + 12);
                const double x2 = x * x, x3 = x2 * x, x4 = x2 * x2;
                const double relFrames = kA + kB * x + kC * x2 + kD * x3 + kE * x4;
                envRate = dbToLin(5.0 / relFrames);
            } else {
                if (std::isnan(diff) || std::isinf(diff)) diff = 1;
                if (maxAtt == -1 || maxAtt < diff) maxAtt = diff;
                const double eff = std::max(0.5, maxAtt), x = 0.25 / eff;
                envRate = 1 - std::pow(x, 1 / attackFrames);
            }
        }
        preBuf[0][wr] = l; preBuf[1][wr] = r;
        const double absIn = std::max(std::abs(l), std::abs(r));
        const double shaped = saturate(absIn, k);
        const double att = absIn <= 0.0001 ? 1.0 : shaped / absIn;
        double attDb = -linToDb(att); attDb = std::max(2.0, attDb);
        const double satRate = dbToLin(attDb / satRelFrames) - 1;
        const bool isRel = att > detAvg; const double rate = isRel ? satRate : 1.0;
        detAvg += (att - detAvg) * rate; detAvg = std::min(1.0, detAvg);
        if (std::isnan(detAvg) || std::isinf(detAvg)) detAvg = 1;
        if (envRate < 1) cgain += (scaledDesired - cgain) * envRate;
        else { cgain *= envRate; cgain = std::min(1.0, cgain); }
        const double post = std::sin(0.5 * M_PI * cgain), tot = masterGain * post;
        l = preBuf[0][rd] * tot; r = preBuf[1][rd] * tot;
        wr = (wr + 1) & (kMaxPre - 1); rd = (rd + 1) & (kMaxPre - 1);
        if (++div == kDiv) div = 0;
    }
};

// ---- エンジン本体 ----
class Engine {
public:
    static constexpr int kPoly = 6, kPool = 16;
    void prepare(double sampleRate) {
        sr = sampleRate; wb = &WaveBank::get(); comp.prepare(sr);
        noise.assign((size_t) (sr * 2), 0.0); uint32_t s = 0x1234567u;
        for (auto& x : noise) { s = s * 1664525u + 1013904223u; x = ((s >> 8) & 0xFFFF) / 32767.5 - 1.0; }
        for (auto& v : pool) { v.active = false; v.hist.assign((size_t) sr + 4, 0.0); }
        chBuf[0].assign(4096, 0.0); chBuf[1].assign(4096, 0.0); chPos = 0;
        lfoPh = pwlPh = chPh = 0; counter = 0; refreshGlobals();
        hpPk = hpA = hpB = Biquad(); lastHpf = -1; orderCtr = 0; sustainOn = false; held.clear();
    }
    void setParams(const Params& p) { S = p.v; refreshGlobals(); }
    const std::array<int, NPARAM>& params() const { return S; }

    void noteOn(int note, double vel) {
        for (auto& v : pool) if (v.active && v.note == note && !v.rel) releaseVoice(v, 0.02);
        int live = 0; Voice* oldest = nullptr;
        for (auto& v : pool) if (v.active && !v.rel) { ++live; if (!oldest || v.order < oldest->order) oldest = &v; }
        if (live >= kPoly && oldest) releaseVoice(*oldest, 0.02);
        Voice* slot = nullptr;
        for (auto& v : pool) if (!v.active) { slot = &v; break; }
        if (!slot) { for (auto& v : pool) if (v.rel && (!slot || v.order < slot->order)) slot = &v; }
        if (!slot) return;
        startVoice(*slot, note, vel);
    }
    void noteOff(int note) {
        if (sustainOn) { held.push_back(note); return; }
        for (auto& v : pool) if (v.active && v.note == note && !v.rel) { releaseVoice(v, 0); break; }
    }
    void sustain(bool on) {
        sustainOn = on;
        if (!on) { for (int n : held) for (auto& v : pool) if (v.active && v.note == n && !v.rel) { releaseVoice(v, 0); break; } held.clear(); }
    }
    void allNotesOff() { held.clear(); for (auto& v : pool) if (v.active && !v.rel) releaseVoice(v, 0); }
    void panic() { for (auto& v : pool) v.active = false; held.clear(); }
    void setCompressorBypass(bool b) { compBypass = b; }          // 試験用（本物のWeb Audioのコンプレッサーは別物なので、外して比べる）
    int activeVoices() const { int n = 0; for (auto& v : pool) n += v.active; return n; }

    // 左右の音を作る（上書き）
    void process(float* L, float* R, int n) {
        updateGlobalsPerBlock();
        for (auto& v : pool) if (v.active) setStatic(v);
        for (int i = 0; i < n; ++i) {
            const double lfoV = tri(lfoPh), pwlV = tri(pwlPh), chV = tri(chPh);
            lfoPh += lfoF / sr; if (lfoPh >= 1) lfoPh -= std::floor(lfoPh);
            pwlPh += pwlF / sr; if (pwlPh >= 1) pwlPh -= std::floor(pwlPh);
            chPh += chF / sr; if (chPh >= 1) chPh -= std::floor(chPh);
            double mix = 0;
            for (auto& v : pool) if (v.active) mix += voiceSample(v, lfoV, pwlV);
            // HPF
            double x = hpB.step(hpA.step(hpPk.step(mix)));
            // コーラス（遅れ 0.0035 ± 0.0016 秒、線形補間）
            chBuf[0][(size_t) chPos] = x;
            const double dtL = 0.0035 + 0.0016 * chV, dtR = 0.0035 - 0.0016 * chV;
            const double wl = readDelay(dtL), wr2 = readDelay(dtR);
            chPos = (chPos + 1) & 4095;
            double l = 0.7 * x + wetGain * wl, r = 0.7 * x + wetGain * wr2;
            if (!compBypass) comp.process(l, r);
            L[i] = (float) l; R[i] = (float) r; ++counter;
        }
    }

private:
    struct Voice {
        bool active = false, rel = false, gate = false, sustainHeld = false;
        int note = 0; double vel = 1; int64_t age = 0, relAt = 0, endAt = 0; uint64_t order = 0;
        // 構造（鳴らし始めに決まる）
        int sawGates = 0; int gm[2] = {0, 0}; bool hasSaw = false; int pulseKind = 0; bool hasSub = false; double subM = .5; bool subP25 = false; bool hasNoise = false;
        int lfoDelayIdx = 0; double lfoDl = 0, lfoRamp = .001;
        // エンベロープ
        double L1 = 0, L2 = 0, L3 = 0, t1 = 0, t2 = 0, tc3 = 1; double relCur = 0, relTc = 1; double gateTarget = 0, gateRelCur = 0;
        // 発振器の位相
        double ph[6] = {0}; size_t noiseIdx = 0;
        std::vector<double> hist; size_t histPos = 0;       // PWM用: 位相の履歴
        double pwmUnwrapped = 0;
        Vcf vcf;
        // 毎ブロック更新される値
        double f = 0, kx2 = 1, ptsBase = 0, egGain = 0, cgGain = 0, dgGain = 0, pgGain = 0, vgGain = 0, gsG = .35, gpG = .3, gbG = 0, gnG = 0, res = 0;
        double pwBase = 0, pwD = 0; double fadeLeft = 1;
    };
    double sr = 44100; const WaveBank* wb = nullptr;
    std::array<int, NPARAM> S = defaultParams().v;
    Voice pool[kPool]; uint64_t orderCtr = 0; int64_t counter = 0;
    std::vector<double> noise; Compressor comp;
    double lfoPh = 0, pwlPh = 0, chPh = 0, lfoF = 1, pwlF = 0, chF = 1, wetGain = 0;
    Biquad hpPk, hpA, hpB; int lastHpf = -1;
    std::vector<double> chBuf[2]; int chPos = 0;
    bool sustainOn = false, compBypass = false; std::vector<int> held;

    static double tri(double p) { return p < .25 ? 4 * p : (p < .75 ? 2 - 4 * p : 4 * p - 4); }
    double readDelay(double dt) const {
        const double d = dt * sr; const int di = (int) d; const double fr = d - di;
        const double a = chBuf[0][(size_t) ((chPos - di) & 4095)], b = chBuf[0][(size_t) ((chPos - di - 1) & 4095)];
        return a + (b - a) * fr;
    }
    void refreshGlobals() {
        lfoF = Tables_LR(S[LFORATE]); pwlF = Tables_PR(S[PWMRATE]); chF = Tables_CR(std::min(127, S[CRS])); wetGain = S[CHORUS] ? 0.7 : 0.0;
        lastHpf = -1; updateGlobalsPerBlock();
    }
    static double Tables_LR(int i) { return LR[std::clamp(i, 0, 127)]; }
    static double Tables_PR(int i) { return PR[std::clamp(i, 0, 127)]; }
    static double Tables_CR(int i) { return CR[std::clamp(i, 0, 127)]; }
    void updateGlobalsPerBlock() {
        if (lastHpf != S[HPF]) {
            lastHpf = S[HPF];
            const double f = S[HPF] == 2 ? 124 : S[HPF] == 3 ? 220 : 10;
            hpPk.setPeaking(106, 0.7071, S[HPF] == 0 ? 6.02 : 0.0, sr);
            hpA.setHighpass(f, 0.54, sr); hpB.setHighpass(f, 1.31, sr);   // Q は dB（Web Audio の highpass の決まり）
        }
    }
    double envValue(const Voice& v, double t) const {              // t = 鳴らし始めからの秒（解放前の曲線）
        if (t < v.t1) return v.t1 > 0 ? v.L1 * t / v.t1 : v.L1;
        if (t < v.t1 + v.t2) return v.L1 + (v.L2 - v.L1) * (t - v.t1) / v.t2;
        return v.L3 + (v.L2 - v.L3) * std::exp(-(t - v.t1 - v.t2) / v.tc3);
    }
    void setStatic(Voice& v) {
        const double kc = 440 * std::pow(2.0, (v.note - 69) / 12.0);
        v.f = kc * 8 / std::pow(2.0, S[DCORNG] + 2);
        v.gsG = .35; v.gpG = S[PULSE] == 3 ? .15 : .3; v.gbG = .35 * std::pow(2.0, S[SUBLEVL]) / 8; v.gnG = S[NOISLVL] * .06;
        const double pw = S[PWPWM] / 127.0; const bool st = S[PWMRATE] == 0;
        v.pwBase = (st ? .5 - pw * .49 : .5 + .245 * pw) / v.f; v.pwD = st ? 0 : .245 * pw / v.f;
        const int vm = S[VCFENV], dm = S[DCOENV]; const double d = S[VCFENVD];
        v.ptsBase = S[VCFFREQ] + (vm == 3 ? v.vel / 220 * d : 0);
        v.egGain = vm == 3 ? 0 : (vm == 1 ? -1 : 1) * d * (vm == 2 ? v.vel : 1);
        v.cgGain = S[VCFLFO] / 4.0;
        const int kf = std::clamp(S[VCFKYBD], 0, 15);
        v.kx2 = ((kc > 261.63 ? KU[kf] : KL[kf]) * (kc - 261.63) + 261.63) / 261.63;
        v.res = S[VCFRESO];
        v.dgGain = (dm % 2 ? -150 : 1200) * S[DCOENVD] / 127.0 * (dm >= 2 ? v.vel : 1);
        v.pgGain = 1200 * std::log2(1 + LV[std::clamp(S[DCOLFO], 0, 127)] / 2);
        v.vgGain = S[VCALEVL] / 127.0 * (S[VCAENV] >= 2 ? DY[std::clamp((int) std::lround(v.vel * 127), 0, 127)] : 1);
    }
    void startVoice(Voice& v, int note, double vel) {
        { auto h = std::move(v.hist); v = Voice(); v.hist = std::move(h); }   // 履歴バッファは作り直さない
        v.active = true; v.note = note; v.vel = vel; v.order = ++orderCtr; v.age = 0; v.gate = S[VCAENV] % 2 == 1;
        v.hasSaw = S[SAW] != 0;
        if (v.hasSaw) { static const int tab[6][2] = {{0, 0}, {0, 0}, {2, 0}, {2, 0}, {8, 0}, {2, 8}}; v.gm[0] = tab[S[SAW]][0]; v.gm[1] = tab[S[SAW]][1]; }
        v.pulseKind = S[PULSE]; v.hasSub = S[SUBLEVL] != 0; v.subM = S[SUB] >= 4 ? .25 : .5; v.subP25 = (S[SUB] == 1 || S[SUB] == 5); v.hasNoise = S[NOISLVL] != 0;
        v.lfoDelayIdx = S[LFODELY];
        if (S[LFODELY]) { v.lfoDl = LD[S[LFODELY]]; v.lfoRamp = S[LFODELY] > 10 ? 1 : .001; }
        const bool up = S[ENVL1] <= S[ENVL2];
        v.t1 = up ? T1[std::clamp((int) std::lround(S[ENVT1] * S[ENVL1] / 127.0), 0, 127)] : T1[S[ENVT1]];
        v.t2 = T1[S[ENVT2]]; const double t3 = (up ? T4 : T3)[S[ENVT3]]; v.tc3 = t3 / 3;
        v.L1 = S[ENVL1] / 127.0; v.L2 = S[ENVL2] / 127.0; v.L3 = S[ENVL3] / 127.0;
        setStatic(v);
        v.gateTarget = v.vgGain;
    }
    void releaseVoice(Voice& v, double Rfix) {
        if (!v.active || v.rel) return;
        const double t = v.age / sr;
        const double R = Rfix > 0 ? Rfix : T4[S[ENVT4]];
        v.relCur = currentEnv(v, t); v.relTc = R / 3;                    // 解放の前の値を先に読む
        if (v.gate) v.gateRelCur = currentGate(v, t);
        v.rel = true; v.relAt = v.age;
        v.endAt = v.age + (int64_t) std::llround((std::min(R, 8.0) * 1.3 + .05) * sr);
    }
    double currentEnv(const Voice& v, double t) const {
        if (!v.rel) return envValue(v, t);
        return v.relCur * std::exp(-(t - v.relAt / sr) / v.relTc);
    }
    double currentGate(const Voice& v, double t) const {
        if (!v.rel) return t < .003 ? v.gateTarget * t / .003 : v.gateTarget;
        return v.gateRelCur * std::exp(-(t - v.relAt / sr) / .017);
    }
    double voiceSample(Voice& v, double lfoV, double pwlV) {
        if (v.age >= v.endAt && v.rel) { v.active = false; return 0; }
        const double t = v.age / sr;
        // LFO の効き始め
        double lg = 1;
        if (v.lfoDelayIdx) { lg = t < v.lfoDl ? 0 : std::min(1.0, (t - v.lfoDl) / v.lfoRamp); }
        const double lfoSig = lfoV * lg;
        const double env = currentEnv(v, t);
        const double cents = v.pgGain * lfoSig + v.dgGain * env;
        const double fm = cents == 0 ? 1.0 : std::exp2(cents / 1200.0);
        double sum = 0;
        auto adv = [&](int k, double mult) { const double fe = v.f * mult * fm; double p = v.ph[k]; const double out = p; v.ph[k] = p + fe / sr; if (v.ph[k] >= 1) v.ph[k] -= std::floor(v.ph[k]); return std::make_pair(out, fe); };
        if (v.hasSaw) {
            auto [p0, f0] = adv(0, 1); double s = wb->saw.at(p0, f0, sr);
            for (int g = 0; g < 2; ++g) if (v.gm[g]) { auto [pq, fq] = adv(1 + g, v.gm[g]); s *= 0.5 + 0.5 * wb->square.at(pq, fq, sr); }
            sum += v.gsG * s;
        }
        if (v.pulseKind == 1 || v.pulseKind == 2) {
            auto [p0, f0] = adv(3, 1); sum += v.gpG * (v.pulseKind == 1 ? wb->p50 : wb->p25).at(p0, f0, sr);
        } else if (v.pulseKind == 3) {
            const double fe = v.f * fm; const double pOld = v.ph[3];
            v.hist[v.histPos] = v.pwmUnwrapped;                          // いまのサンプルの位相を記録
            const double s0 = wb->saw.at(pOld - std::floor(pOld), fe, sr);
            // DelayNode: 遅れ = (幅の基準 + PWMのLFO * 量) / f  秒。遅れた分だけ前の位相でノコギリ波を読む
            const double dly = (v.pwBase + v.pwD * pwlV) * sr;
            double del = 0;
            if ((double) v.age - dly >= 0 && dly < (double) v.hist.size() - 3) {
                const double idx = (double) v.histPos - dly; const long n = (long) v.hist.size();
                const double ii = std::floor(idx), fr = idx - ii; long i0 = (long) ii; i0 = ((i0 % n) + n) % n; const long i1 = (i0 + 1) % n;
                const double u = v.hist[(size_t) i0] + (v.hist[(size_t) i1] - v.hist[(size_t) i0]) * fr;
                del = wb->saw.at(u - std::floor(u), fe, sr);
            }
            v.histPos = (v.histPos + 1) % v.hist.size(); v.pwmUnwrapped += fe / sr; v.ph[3] = pOld + fe / sr; v.ph[3] -= std::floor(v.ph[3]);
            sum += v.gpG * (s0 - del);
        }
        if (v.hasSub) { auto [p0, f0] = adv(4, v.subM); sum += v.gbG * (v.subP25 ? wb->p25 : wb->p50).at(p0, f0, sr); }
        if (v.hasNoise) { sum += v.gnG * noise[v.noiseIdx]; v.noiseIdx = (v.noiseIdx + 1) % noise.size(); }
        const double pts = v.ptsBase + env * v.egGain + lfoSig * v.cgGain;
        double y = v.vcf.step(sum, pts, v.kx2, v.res, sr);
        const double amp = v.gate ? currentGate(v, t) : env * v.vgGain;
        ++v.age;
        return y * amp;
    }
};

}  // namespace aj
