// One hit of every pad but cymbals and risers, dry and mono, 48 kHz floats: <folder>/<kit>_<pad>.f32 and list.txt (kit|pad|kit's name|role|pad's name). 1.0.14, for note.py.
//   g++ -std=c++17 -O2 -w -I. niilbongo/tools/audit/padhits.cpp -lpthread -o /tmp/padhits && /tmp/padhits <folder> [velocity 0-1] [semitones] [character -1..1, 99: the kit's own]
#include <atomic>
#include <cstdio>
#include <thread>
#include "../../engine/Drums.h"
#include "../../engine/Factory.h"
using namespace nb;
int main(int argc, char** argv) {
    if (argc < 2) return 1; const std::string out = argv[1]; const float vel = argc > 2 ? (float)std::atof(argv[2]) : 1, semis = argc > 3 ? (float)std::atof(argv[3]) : 0, character = argc > 4 ? (float)std::atof(argv[4]) : 99;
    std::vector<std::pair<int, int>> jobs; FILE* list = std::fopen((out + "/list.txt").c_str(), "w"); if (!list) return 1;
    for (int k = 0; k < kNumFactoryKits; ++k) { std::string roles[kPads]; const Kit kit = factoryKit(k, roles);
        for (int i = 0; i < kPads; ++i) if (kit.pad[i].layers() && (int)std::lround(kit.pad[i].layer[0].model) != Bronze && roles[i] != "riser") { jobs.push_back({k, i}); std::fprintf(list, "%d|%d|%s|%s|%s\n", k, i, kFactoryKits[k].name, roles[i].c_str(), kit.pad[i].name); } }
    std::fclose(list); std::atomic<int> next{0}; std::vector<std::thread> t;
    for (int n = 0; n < 4; ++n) t.emplace_back([&] { for (int j; (j = next++) < (int)jobs.size();) {
        Kit kit = factoryKit(jobs[j].first); Pad& p = kit.pad[jobs[j].second]; for (auto& l : p.layer) l.vary = 0; p.fx.pan = p.fx.reverb = p.fx.delay = 0; p.fx.tune += semis; if (character < 2) p.fx.character = character;
        const auto x = renderPad(kit, jobs[j].second, vel, 48000, 6); std::vector<float> m(x.size() / 2); for (size_t i = 0; i < m.size(); ++i) m[i] = .5f * (x[2 * i] + x[2 * i + 1]);
        if (FILE* f = std::fopen((out + "/" + std::to_string(jobs[j].first) + "_" + std::to_string(jobs[j].second) + ".f32").c_str(), "wb")) { std::fwrite(m.data(), 4, m.size(), f); std::fclose(f); } } });
    for (auto& x : t) x.join(); std::printf("%d pads\n", (int)jobs.size());
}
