// 画面なしで、プラグイン本体（AJProcessor）を動かして確かめる試験。
// 使い方: ProcTest [FACTORYB.SYX] [AJ6_SOUND.syx]
#include <chrono>
#include <cmath>
#include "../Source/PluginProcessor.h"
static int fails = 0;
#define CHECK(c, msg) do { if (!(c)) { ++fails; std::printf("  NG: %s\n", msg); } else std::printf("  OK: %s\n", msg); } while (0)

static void setParam(AJProcessor& p, const char* id, float real) { auto* par = p.apvts.getParameter(id); par->setValueNotifyingHost(par->convertTo0to1(real)); }
static std::unique_ptr<AJProcessor> make(double sr, int blk) {
    auto p = std::make_unique<AJProcessor>(); p->setRateAndBufferSizeDetails(sr, blk); setParam(*p, "MASTER", 1.0f); p->prepareToPlay(sr, blk); return p;
}
using Ev = std::vector<std::pair<int, juce::MidiMessage>>;
static std::vector<float> run(AJProcessor& p, int n, const Ev& ev, int block = 128) {
    std::vector<float> out; juce::AudioBuffer<float> b(2, block);
    for (int pos = 0; pos < n; pos += block) {
        juce::MidiBuffer mb; for (auto& e : ev) if (e.first >= pos && e.first < pos + block) mb.addEvent(e.second, e.first - pos);
        b.clear(); p.processBlock(b, mb); for (int i = 0; i < block; ++i) out.push_back(b.getSample(0, i));
    }
    return out;
}
static float peak(const std::vector<float>& v, size_t a = 0, size_t z = SIZE_MAX) { float m = 0; for (size_t i = a; i < std::min(z, v.size()); ++i) m = std::max(m, std::abs(v[i])); return m; }
static bool finite(const std::vector<float>& v) { for (float x : v) if (!std::isfinite(x)) return false; return true; }
static juce::MidiMessage on(int n, int v = 100) { return juce::MidiMessage::noteOn(1, n, (juce::uint8) v); }
static juce::MidiMessage off(int n) { return juce::MidiMessage::noteOff(1, n); }

int main(int argc, char** argv) {
    juce::ScopedJuceInitialiser_GUI init;
    std::printf("[1] プラグイン本体の音 = エンジン単体の音（1サンプルずつ同じ）\n");
    {
        auto p = make(44100, 128);
        auto out = run(*p, 44100, { { 0, on(60) }, { 20000, off(60) }, { 9000, on(67, 80) } });
        aj::Engine e; e.prepare(44100); e.setParams(aj::defaultParams());
        std::vector<float> L(44100), R(44100); e.process(L.data(), R.data(), 0);
        long pos = 0; std::vector<std::tuple<long, int, int>> evs = { { 0, 1, 60 }, { 9000, 1, 67 }, { 20000, 0, 60 } }; size_t ei = 0;
        while (pos < 44100) {
            while (ei < evs.size() && std::get<0>(evs[ei]) <= pos) { auto [t, k, n] = evs[ei++]; if (k) e.noteOn(n, n == 67 ? 80 / 127.0 : 100 / 127.0); else e.noteOff(n); }
            long n = std::min<long>(128, 44100 - pos); if (ei < evs.size()) n = std::min<long>(n, std::get<0>(evs[ei]) - pos); if (n <= 0) n = 1;
            e.process(L.data() + pos, R.data() + pos, (int) n); pos += n;
        }
        int diff = 0; for (int i = 0; i < 44100; ++i) if (out[(size_t) i] != L[(size_t) i]) ++diff;
        std::printf("  違うサンプル数=%d ピーク=%.3f\n", diff, peak(out)); CHECK(diff == 0 && peak(out) > 0.05f, "エンジン単体と完全に同じ音が出る");
    }
    std::printf("[2] 2つ同時に立ち上げても混ざらない\n");
    {
        auto a = make(44100, 128), b = make(44100, 128), c = make(44100, 128);
        auto oa = run(*a, 20000, { { 0, on(64, 90) } }); auto ob = run(*b, 20000, {}); auto oc = run(*c, 20000, { { 0, on(64, 90) } });
        CHECK(peak(oa) > 0.05f && peak(ob) == 0.f, "片方だけ鳴らす→もう片方は無音"); CHECK(oa == oc, "同じ演奏なら、何個目でも同じ音");
        std::vector<std::unique_ptr<AJProcessor>> many; for (int i = 0; i < 40; ++i) many.push_back(make(44100, 128)); CHECK(many.size() == 40, "40個同時に作れる（枠の数に制限がない）");
    }
    std::printf("[3] 44.1k / 48k / 96k で動く。割れない・無音にならない\n");
    for (double sr : { 44100.0, 48000.0, 96000.0 }) {
        auto p = make(sr, 512); auto out = run(*p, (int) sr, { { 0, on(60) }, { 0, on(64) }, { 0, on(67) }, { (int) sr / 2, off(60) } }, 512);
        char m[100]; std::snprintf(m, sizeof m, "%.0fHz: 音が出て、割れない（ピーク%.2f）", sr, peak(out)); CHECK(peak(out) > 0.1f && peak(out) < 1.0f && finite(out), m);
    }
    std::printf("[4] つまみで音が変わる / 保存と復元 / ブロックの大きさが違っても同じ音\n");
    {
        auto rms = [](const std::vector<float>& v, size_t a, size_t z) { double e = 0; for (size_t i = a; i < z; ++i) e += (double) v[i] * v[i]; return std::sqrt(e / (double) (z - a)); };
        auto p = make(44100, 128); setParam(*p, "vcfenvd", 0); setParam(*p, "vcffreq", 120); auto bright = run(*p, 20000, { { 0, on(72) } });
        auto q = make(44100, 128); setParam(*q, "vcfenvd", 0); setParam(*q, "vcffreq", 20); auto dark = run(*q, 20000, { { 0, on(72) } });
        std::printf("  明るい音のRMS=%.4f  暗い音のRMS=%.4f\n", rms(bright, 5000, 20000), rms(dark, 5000, 20000));
        CHECK(rms(dark, 5000, 20000) < 0.8 * rms(bright, 5000, 20000), "FREQを下げると音が小さくなる（ローパス）");
        juce::MemoryBlock mb; q->getStateInformation(mb);
        AJProcessor r; r.setStateInformation(mb.getData(), (int) mb.getSize()); r.setRateAndBufferSizeDetails(44100, 128); setParam(r, "MASTER", 1.0f); r.prepareToPlay(44100, 128);
        auto again = run(r, 20000, { { 0, on(72) } }); CHECK(again == dark, "保存→復元で、同じ音になる");
        auto big = make(44100, 1024); auto o2 = run(*big, 20480, { { 0, on(72) } }, 1024); auto sm = make(44100, 64); auto o3 = run(*sm, 20480, { { 0, on(72) } }, 64);
        bool same = true; for (int i = 0; i < 20000; ++i) same &= (o2[(size_t) i] == o3[(size_t) i] || std::abs(o2[(size_t) i] - o3[(size_t) i]) < 1e-6f); CHECK(same, "ブロックが64でも1024でも同じ音");
    }
    std::printf("[5] サスティンペダルと All Notes Off\n");
    {
        auto p = make(44100, 128);
        auto out = run(*p, 44100, { { 0, on(60) }, { 2000, juce::MidiMessage::controllerEvent(1, 64, 127) }, { 4000, off(60) }, { 30000, juce::MidiMessage::controllerEvent(1, 64, 0) } });
        CHECK(peak(out, 10000, 25000) > 0.02f, "ペダルを踏んでいる間は、鍵盤を離しても鳴り続ける");
        auto q = make(44100, 128); setParam(*q, "envt4", 10); auto o2 = run(*q, 20000, { { 0, on(60) }, { 5000, juce::MidiMessage::allNotesOff(1) } }); CHECK(peak(o2, 15000) < peak(o2, 2000, 5000) * 0.1f, "All Notes Off で音が止まる（解放して消える）");
    }
    std::printf("[6] 重さ（6音和音を10秒ぶん作る時間）\n");
    {
        auto p = make(44100, 256); setParam(*p, "pulse", 3); setParam(*p, "saw", 5); setParam(*p, "chorus", 1); setParam(*p, "vcfreso", 90);
        Ev ev; for (int i = 0; i < 6; ++i) ev.push_back({ 0, on(48 + 4 * i) });
        auto t0 = std::chrono::steady_clock::now(); auto out = run(*p, 441000, ev, 256); double sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        std::printf("  10秒ぶんの音を %.2f 秒で作った（CPU使用率の目安 %.0f%%）\n", sec, sec / 10 * 100); CHECK(sec < 5.0 && finite(out), "リアルタイムの半分より速い");
    }
    if (argc > 1) {
        std::printf("[7] syx読み込み（ファクトリー64音）\n");
        auto p = make(44100, 128); const int n = p->loadSyx(juce::File(argv[1]));
        CHECK(n == 64, "64音読めた"); if (n == 64) {
            std::printf("  1音目=\"%s\" 2音目=\"%s\"\n", p->bank[0].name().c_str(), p->bank[1].name().c_str());
            p->applyTone(p->bank[1]); auto out = run(*p, 30000, { { 0, on(60) } });
            CHECK(p->currentName() == juce::String(p->bank[1].name()) && peak(out) > 0.02f, "音色を切り替えて鳴らせる");
            auto cur = p->currentTone(); CHECK(cur.r == p->bank[1].r, "切り替え後に取り出した音色が、読んだものと同じ（32バイト全部）");
            int silent = 0, loud = 0, bad = 0; float worst = 0;
            for (size_t i = 0; i < p->bank.size(); ++i) {
                auto q = make(48000, 256); q->applyTone(p->bank[i]);
                auto o = run(*q, 48000, { { 0, on(60) }, { 0, on(64) }, { 0, on(67) }, { 24000, off(60) }, { 24000, off(64) }, { 24000, off(67) } }, 256);
                const float pk = peak(o); worst = std::max(worst, pk); if (pk < 1e-4f) ++silent; if (pk > 1.0f) ++loud; if (!finite(o)) ++bad;
            }
            std::printf("  64音（3音和音）: 無音=%d 音割れ(>1.0)=%d 異常値=%d 最大ピーク=%.2f\n", silent, loud, bad, worst);
            CHECK(loud == 0 && bad == 0 && silent <= 1, "64音のどれも1.0を超えず、異常値(NaN)もない（無音は、中身が空の1枠だけ）");
            // syx 書き出し → 読み直し
            auto bytes = aj::buildSyx(p->bank); auto back = aj::parseSyx(bytes.data(), bytes.size()); bool eq = back.size() == 64; for (size_t i = 0; eq && i < 64; ++i) eq = back[i].r == p->bank[i].r;
            CHECK(eq, "まとめて書き出して読み直すと、64音とも同じ");
        }
    }
    if (argc > 2) {
        std::printf("[8] FM-1 の AJ6 形式\n"); auto p = make(44100, 128); const int n = p->loadSyx(juce::File(argv[2])); CHECK(n == 1, "AJ6を1音読めた");
        if (n == 1) { p->applyTone(p->bank[0]); auto out = run(*p, 30000, { { 0, on(60) } }); CHECK(peak(out) > 0.02f, "AJ6から変換した音が鳴る"); }
    }
    std::printf("\n%s (%d 件の失敗)\n", fails ? "失敗あり" : "すべて合格", fails); return fails ? 1 : 0;
}
