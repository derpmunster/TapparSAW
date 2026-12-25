// Every factory pad at two strengths, held and short, three grooves of every kit, and its main groove in the FX states with a room, each as one
// number made of all its samples. Two versions that print the same lines play the same samples: bash niilbongo/dev/same.sh <commit>
#include <atomic>
#include <cstdio>
#include <memory>
#include <string>
#include <thread>
#include <vector>
#include "niilbongo/engine/Drums.h"
#include "niilbongo/engine/Factory.h"
#include "niilbongo/engine/KitFile.h"
using namespace nb;

static constexpr int kKits = 23; // the kits of 1.0.14: new ones have nothing to be compared with

// the kits' sounds are compared, so the grooves go without the hand that 1.1.0 keeps the time with; a version from before has no such mark
template <class D> auto plain(D& d, int) -> decltype(d.leans = false, void()) { d.leans = false; }
template <class D> void plain(D&, long) {}

struct Player {
    std::unique_ptr<Drums> d = std::make_unique<Drums>(); std::string* out; float L[256], R[256]; float* o[2] = {L, R};
    explicit Player(std::string& to) : out(&to) { d->setSampleRate(48000); d->follow = false; }
    uint64_t blocks(int count) {
        uint64_t h = 1469598103934665603ull;
        for (int b = 0; b < count; ++b) { d->render(o, 1, 256); for (int i = 0; i < 256; ++i) for (float v : {L[i], R[i]}) { uint32_t bits; std::memcpy(&bits, &v, 4); h = (h ^ bits) * 1099511628211ull; } }
        return h;
    }
    template <class... A> void line(uint64_t h, const char* what, A... a) { char s[160]; std::snprintf(s, sizeof s, what, a...); char n[24]; std::snprintf(n, sizeof n, " %016llx\n", (unsigned long long)h); *out += s; *out += n; }
    void groove(int number) { { std::lock_guard<std::mutex> g(d->edit); plain(*d, 0); d->setGroove(number); } d->setTempo(d->groove.bpm); d->grooveOn = true; }
};

static void pads(int k, std::string& out) {
    Player p(out); { std::lock_guard<std::mutex> g(p.d->edit); p.d->kit = factoryKit(k); }
    for (int i = 0; i < kPads; ++i) if (p.d->kit.pad[i].name[0]) for (float v : {.45f, 1.f}) { p.d->flush(); p.d->trigger(i, v, v < 1 ? 6000 : 0); p.line(p.blocks(110), "kit %d pad %d %.2f", k, i, v); }
}
static void grooves(int k, std::string& out) {
    Player p(out); { std::lock_guard<std::mutex> g(p.d->edit); p.d->kit = factoryKit(k); }
    for (int g : {0, 7, 15}) { p.d->flush(); p.groove(k * 16 + g); p.line(p.blocks(1200), "kit %d groove %d", k, g); p.d->grooveOn = false; }
}
static void rooms(int k, std::string& out) { // the room grows while it plays (kits from before 1.0.13, with the reverb of then: old.sh)
    for (int fx : {1, 2, 3}) for (float aggro : {.5f, .1f}) {
        Player p(out); { std::lock_guard<std::mutex> g(p.d->edit); p.d->kit = factoryKit(k); p.d->kit.applyFx(fx, false); p.d->kit.aggro = aggro; } p.groove(k * 16 + 3);
        const uint64_t first = p.blocks(400); { std::lock_guard<std::mutex> g(p.d->edit); p.d->kit.master[MRevSize] = .9f; } p.line(first ^ p.blocks(300) * 3, "kit %d room 1 fx %d aggro %.1f", k, fx, aggro);
    }
}

int main() {
    std::vector<std::string> out(kKits * 3); std::atomic<int> next{0}; std::vector<std::thread> workers;
    for (unsigned w = 0; w < std::max(1u, std::thread::hardware_concurrency()); ++w) workers.emplace_back([&] { for (int j; (j = next++) < kKits * 3;) (j % 3 == 0 ? pads : j % 3 == 1 ? grooves : rooms)(j / 3, out[j]); });
    for (auto& t : workers) t.join(); for (auto& s : out) std::fputs(s.c_str(), stdout);
}
