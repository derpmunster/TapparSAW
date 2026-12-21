// 1.0.11 headroom: per kit, in one FX state, how much the master limiter takes off the kit's base grooves (median of RMS unlimited minus limited),
// its largest take, the median 99.9 % peak without it (dBFS) and the median loudness with it. Prints: kit state take max peak loudness.
// Built from the repository root like the other benches; run once per state (0 Dry, 1 Room, 2 Mix, 3 Big). In 1.0.11 every state's trim in
// tools/fxtrims.txt was lowered by its take + 1.5 dB (takes were 0.5 to 4.9 dB, now 0.1 to 2.5), then fxlevel twice and aggrotrim.py.
#include <cstdio>
#include <cmath>
#include <memory>
#include <map>
#include <vector>
#include <algorithm>
#include <cstdlib>
#include "niilbongo/engine/Drums.h"
#include "niilbongo/engine/Factory.h"
using namespace nb;
static void run(int k, int num, int st, float lim, double* rms, float* pk) {
  auto d = std::make_unique<Drums>(); d->setSampleRate(48000);
  { std::lock_guard<std::mutex> g(d->edit); Kit kit = factoryKit(k); kit.applyFx(st,false); kit.master[MLimit] = lim; d->kit = kit; d->setGroove(num); }
  d->setTempo(d->groove.bpm); d->grooveOn = true; long bar = std::lround(48000*60.0/d->groove.bpm*4); float L[480],R[480]; float* o[2]={L,R};
  double e=0; std::vector<float> a; a.reserve(4*bar+480);
  for (long at=0; at<4*bar; at+=480) { d->render(o,1,480); for(int i=0;i<480;++i){ float m=(L[i]+R[i])*.5f; e+=m*m; a.push_back(std::max(std::fabs(L[i]),std::fabs(R[i]))); } }
  *rms = 10*log10(e/(4*bar)+1e-20); std::sort(a.begin(), a.end()); *pk = 20*log10(a[(size_t)(a.size()*.999)]+1e-9);
}
int main(int argc, char** argv){
  const int st = atoi(argv[1]);
  std::map<int, std::vector<double>> red, loud; std::map<int, std::vector<double>> pks;
  for (const auto& g : kFactoryGrooves) { if (g.number >= 4096) continue; double r1, r0; float p1, p0; run(g.kit, g.number, st, 1, &r1, &p1); run(g.kit, g.number, st, 0, &r0, &p0); red[g.kit].push_back(r0 - r1); pks[g.kit].push_back(p0); loud[g.kit].push_back(r1); }
  for (auto& [k, v] : red) { auto p = pks[k]; auto l = loud[k]; std::sort(v.begin(), v.end()); std::sort(p.begin(), p.end()); std::sort(l.begin(), l.end()); printf("%d %d %.2f %.2f %.2f %.2f\n", k, st, v[v.size()/2], v.back(), p[p.size()/2], l[l.size()/2]); }
}
