#define main bmain
#include "b.cpp"
#undef main
int main() { long a = rss(); std::vector<std::unique_ptr<Instrument>> q; for (int i = 0; i < 20; ++i) { q.push_back(std::make_unique<Instrument>()); auto& s = q.back()->synth; s.setSampleRate(48000); s.set(DlMix, .5f); s.set(RvMix, .5f); s.set(ChMix, .5f); Wave w = makeShape(Shape::Sine); s.waves[0].set(w); s.waves[1].set(w); std::vector<float> L(48000 * 8), R(L); s.noteOn(note(60)); s.render(L.data(), R.data(), L.size()); } printf("everything on: %.2f MB\n", (rss() - a) / 20480.); }
