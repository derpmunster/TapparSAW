// What the desk of every cinematic hit has to be set to, measured over many strikes. niilbongo/dev/hitlevels.sh builds and runs it.
// Every line: name | velocity | note | top peak over out body, in dB. top and peak: how much louder the press finds the strike than
// HitSound::guess says, and how high the sound still stands behind the press, over the same guess. over: the peak once the strike's crack is
// on top. out: the peak at the end, body: the same without the booms.
//   hitlevels <strikes> [note ...]      the notes in semitones from the pad's own (if none is given: 0, and six over the whole range of a tonal one)
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>
#include "../engine/Hits.h"
using namespace nb;

int main(int argc, char** argv) {
    const int strikes = argc > 1 ? std::atoi(argv[1]) : 24; std::vector<float> notes; for (int i = 2; i < argc; ++i) notes.push_back((float)std::atof(argv[i]));
    struct Job { int hit; float velocity, note; std::string line; }; std::vector<Job> jobs;
    for (int k = 0; k < kHitCount; ++k) for (float n : !notes.empty() ? notes : kHits[k].tonal() ? std::vector<float>{-6, 0, 6, 12, 19, 25} : std::vector<float>{0}) for (float v : {1.f, .75f, .5f, .25f}) jobs.push_back({k, v, n, ""});
    HitRecipe::warm(); std::atomic<int> next{0}; std::vector<std::thread> work;
    for (unsigned t = 0; t < std::max(1u, std::thread::hardware_concurrency()); ++t) work.emplace_back([&] {
        const engine::FlushDenormals guard; auto s = std::make_unique<HitSound>(); s->prepare(48000); constexpr int most = 17 * 48000; std::vector<float> l(most), r(most);
        for (int i; (i = next++) < (int)jobs.size();) { Job& j = jobs[i]; const HitKind& kind = kHits[j.hit]; const int n = kind.cymbal && kind.cymbal->swell > 0 ? 4 * 48000 : kind.note && kind.note->speak > 100 ? 2 * 48000 : 48000; /* one that comes up slowly is watched for longer */ HitSound::Level set; set.top = 200; double got[5] = {}, guess = 0;
            for (int pass = 0; pass < 4; ++pass) { double sum = 0, bare = 0, guessed = 0; // each place on the desk needs the one before it set
                for (int k = 0; k < strikes; ++k) { Rng each; each.s = 77777u * (k + 1) + 13 * j.hit + 1; HitSound::Heard h; s->heard = &h; HitRecipe q(*s, kHits[j.hit], j.velocity, j.note, each); guessed += s->guess(q.desk); s->strike(q.desk, set); const int m = std::max(n, std::min(most, (int)(48000 * (s->due + .5f)))); /* what leads up to something is loudest there */ s->get(l.data(), r.data(), m);
                    sum += 20 * std::log10(pass == 0 ? std::sqrt(h.top) : pass == 1 ? h.peak : pass == 2 ? h.over : h.out); bare += 20 * std::log10(h.body); }
                sum /= strikes; got[pass] = sum; if (pass == 0) { set.top = (float)sum; guess = guessed / strikes; } if (pass == 1) set.into = (float)std::pow(10, -sum / 20); if (pass == 2) set.over = (float)std::pow(10, sum / 20); if (pass == 3) got[4] = bare / strikes; }
            char b[200]; std::snprintf(b, sizeof b, "%s | %.2f | %g | %.2f %.2f %.2f %.2f %.2f", kHits[j.hit].name, j.velocity, j.note, got[0] - guess, got[1] - guess, got[2], got[3], got[4]); j.line = b; s->heard = nullptr; }
    });
    for (auto& w : work) w.join(); for (auto& j : jobs) std::puts(j.line.c_str());
}
