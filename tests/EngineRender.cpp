// 画面なしで、エンジンだけを動かして音をファイルに書き出す試験用プログラム。
// 使い方: EngineRender scenario.txt out.f32 [sr]
#include <cstdio>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include "../Source/AlphaJEngine.h"
static const char* NAMES[aj::NPARAM] = {"lforate","lfodely","dcolfo","vcflfo","dcorng","saw","pulse","pwpwm","pwmrate","sub","sublevl","noislvl","dcoenv","dcoenvd","hpf","vcffreq","vcfreso","vcfenvd","vcfenv","vcfkybd","envt1","envl1","envt2","envl2","envt3","envl3","envt4","vcalevl","vcaenv","chorus","crs"};
struct Ev { long at; char kind; int a; double b; };
int main(int argc, char** argv) {
    if (argc < 3) { std::fprintf(stderr, "usage\n"); return 1; }
    double sr = argc > 3 ? std::atof(argv[3]) : 44100; long total = 0;
    aj::Params P = aj::defaultParams(); std::vector<Ev> evs;
    std::ifstream f(argv[1]); std::string line;
    while (std::getline(f, line)) {
        std::istringstream is(line); std::string c; is >> c;
        if (c == "dur") { double d; is >> d; total = (long) std::llround(d * sr); }
        else if (c == "p") { std::string n; int v; is >> n >> v; for (int i = 0; i < aj::NPARAM; ++i) if (n == NAMES[i]) P.v[(size_t) i] = v; }
        else if (c == "on") { long t; int n; double v; is >> t >> n >> v; evs.push_back({t, 'o', n, v}); }
        else if (c == "off") { long t; int n; is >> t >> n; evs.push_back({t, 'f', n, 0}); }
        else if (c == "set") { long t; std::string n; int v; is >> t >> n >> v; for (int i = 0; i < aj::NPARAM; ++i) if (n == NAMES[i]) evs.push_back({t, 's', i, (double) v}); }
    }
    std::stable_sort(evs.begin(), evs.end(), [](const Ev& a, const Ev& b) { return a.at < b.at; });
    aj::Engine E; E.prepare(sr); E.setParams(P); if (std::getenv("NOCOMP")) E.setCompressorBypass(true);
    std::vector<float> L((size_t) total), R((size_t) total); size_t ei = 0; long pos = 0;
    while (pos < total) {
        while (ei < evs.size() && evs[ei].at <= pos) {
            const auto& e = evs[ei++];
            if (e.kind == 'o') E.noteOn(e.a, e.b); else if (e.kind == 'f') E.noteOff(e.a);
            else { auto p = E.params(); aj::Params q; q.v = p; q.v[(size_t) e.a] = (int) e.b; E.setParams(q); }
        }
        long n = std::min<long>(128, total - pos);
        if (ei < evs.size()) n = std::min<long>(n, std::max<long>(1, evs[ei].at - pos));
        E.process(L.data() + pos, R.data() + pos, (int) n); pos += n;
    }
    std::ofstream o(argv[2], std::ios::binary); o.write((char*) L.data(), (long) (total * 4)); o.write((char*) R.data(), (long) (total * 4));
    std::printf("rendered %ld samples\n", total);
}
