// Stage 0 audit (long-run prompt, 2026-12-21): every factory groove as it plays (swing and feel included), one line a groove then one a hit:
//   g++ -std=c++17 -O2 -w -I. niilbongo/tools/audit/groovedump.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/nbdump && /tmp/nbdump > /tmp/grooves.txt
//   G <number> <kit> <family> <bpm> <steps> <swing> <feel> <hits> <label>|<name>
//   <at in sixteenths> <pad> <written step> <velocity>
#include "niilbongo/engine/Drums.h"
#include "niilbongo/engine/Factory.h"
using namespace nb;
int main() {
    auto p = std::make_unique<Pattern>();
    for (int i = 0; i < kNumFactoryGrooves; ++i) {
        const FactoryGroove& g = kFactoryGrooves[i]; readGroove(writtenAnew(g.number), *p); p->number = g.number; oneHat(*p, factoryKit(g.kit)); timeHand(*p, 1); twoHands(*p); realHats(*p); playRolls(*p, 1);
        std::printf("G %d %d %d %g %d %g %g %d %s|%s\n", g.number, g.kit, g.family, g.bpm, p->steps, g.swing, g.feel, p->count, g.label, g.name);
        for (int h = 0; h < p->count; ++h) std::printf("%.4f %d %d %.4f\n", p->hit[h].at, p->hit[h].pad, p->hit[h].step, p->hit[h].vel);
    }
}
