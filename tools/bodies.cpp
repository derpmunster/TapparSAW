// Writes the built-in Morph instruments from their recordings (see CREDITS.md):
//   bodies b name=file.wav ~name=file.wav ... > engine/Bodies.cpp      modes, tone colour and noise grains; a ~ marks blown and bowed sources, name@hz= gives the pitch
//   bodies m name=file.wav ...                                         tone maps, as lines for engine/Imprints.cpp
#define BODIES_TOOL
#include <cstdio>
#include <fstream>
#include <iterator>
#include "engine/Imprint.h"
using namespace engine;
static std::string num(float x) { char t[32]; snprintf(t, sizeof t, "%.4g", x); if (!strpbrk(t, ".e")) strcat(t, "."); return std::string(t) + "f"; }
int main(int c, char** v) {
    const bool maps = c > 1 && v[1][0] == 'm';
    if (!maps) printf("// Modes, tone colour and noise grains of the built-in Morph instruments, worked out by tools/bodies.cpp from public-domain (CC0)\n// recordings by Versilian Studios. See CREDITS.md.\n#include <mutex>\n#include \"Imprint.h\"\nnamespace engine {\nnamespace {\nstruct Packed { int modes; float held, knock, breath, swell, fade, ref; const float* numbers; const char* noise; }; // numbers: ratio, level and ring of every mode, then the tone colour\n");
    std::string table;
    for (int a = 2; a < c; ++a) {
        std::string arg = v[a]; const bool blown = arg[0] == '~'; if (blown) arg.erase(0, 1); double given = 0; if (const size_t g = arg.find('@'); g != std::string::npos) { given = atof(arg.c_str() + g + 1); arg.erase(g, arg.find('=') - g); } const size_t eq = arg.find('='); std::ifstream in(arg.substr(eq + 1), std::ios::binary); std::vector<uint8_t> d((std::istreambuf_iterator<char>(in)), {}); std::vector<float> m; double r;
        if (!readAudio(d.data(), d.size(), m, r)) { fprintf(stderr, "cannot read %s\n", v[a]); return 1; }
        if (maps) { // one frame per 20 ms, up to three seconds
            Imprint im; if (!analyse(m.data(), std::min(m.size(), (size_t)(r * 3.2)), r, arg.substr(0, eq).c_str(), im)) return 1; const int frames = std::min(150, (im.frames + 1) / 2); printf("    {\"%s\", %d, \"", im.name, frames);
            for (int f = 0; f < frames; ++f) for (int b = 0; b < kBands; ++b) { int x = 33 + (im.level[(size_t)f * 2 * kBands + b] * 93 + 127) / 255; if (x > 125) x = 125; if (x >= 92) ++x; if (x == '"') x = '#'; if (x == '?') putchar('\\'); putchar(x); } printf("\"},\n"); continue; }
        const BodyModel b = analyseBody(m.data(), std::min(m.size(), (size_t)(r * 12)), r, blown, given); fprintf(stderr, "%-16s %2d modes, %4.0f Hz, held %.2f, knock %.2f, breath %.2f, swell %.2f s, fade %.2f s\n", arg.substr(0, eq).c_str(), b.modes, b.ref, b.held, b.knock, b.breath, b.swell, b.fade);
        printf("const float n%d[] = {", a - 1); for (const float* p : {b.ratio, b.gain, b.ring}) for (int k = 0; k < b.modes; ++k) printf("%s,", num(p[k]).c_str()); if (b.held > .5f) for (float t : b.tone) printf("%s,", num(std::round(t * 10) / 10).c_str()); printf("}; // %s\nconst char t%d[] =", arg.substr(0, eq).c_str(), a - 1);
        std::string s; for (size_t i = 0; i < b.noise.size(); i += 4) { uint32_t u = 0; for (int k = 0; k < 4; ++k) u = u << 8 | b.noise[i + k]; char q[5]; for (int k = 4; k >= 0; --k) { int x = 40 + u % 85; u /= 85; if (x >= 63) ++x; if (x >= 92) ++x; q[k] = (char)x; } s.append(q, 5); }
        for (size_t i = 0; i < s.size(); i += 200) printf("\n    \"%s\"", s.substr(i, 200).c_str()); printf(";\n");
        table += "    {" + std::to_string(b.modes) + ", " + num(b.held) + ", " + num(b.knock) + ", " + num(b.breath) + ", " + num(b.swell) + ", " + num(b.fade) + ", " + num(b.ref) + ", n" + std::to_string(a - 1) + ", t" + std::to_string(a - 1) + "},\n";
    }
    if (!maps) printf("const Packed kPacked[] = {\n%s};\n} // namespace\n\nstd::shared_ptr<const BodyModel> builtInBody(int index) {\n    static std::mutex m; static std::shared_ptr<const BodyModel> done[sizeof kPacked / sizeof kPacked[0]]; std::lock_guard<std::mutex> g(m);\n    if (index < 0 || index >= (int)(sizeof kPacked / sizeof kPacked[0])) return nullptr;\n    if (!done[index]) {\n        auto b = std::make_shared<BodyModel>(); const Packed& p = kPacked[index]; b->modes = p.modes; b->held = p.held; b->knock = p.knock; b->breath = p.breath; b->swell = p.swell; b->fade = p.fade; b->ref = p.ref;\n        for (int k = 0; k < p.modes; ++k) { b->ratio[k] = p.numbers[k]; b->gain[k] = p.numbers[p.modes + k]; b->ring[k] = p.numbers[2 * p.modes + k]; } if (b->held > .5f) for (int k = 0; k < kBands; ++k) b->tone[k] = p.numbers[3 * p.modes + k];\n        const char* t = p.noise; for (size_t i = 0; i < b->noise.size(); i += 4) { uint32_t u = 0; for (int k = 0; k < 5; ++k) { int x = (unsigned char)*t++; if (x > 92) --x; if (x > 63) --x; u = u * 85 + (uint32_t)(x - 40); } for (int k = 0; k < 4; ++k) b->noise[i + k] = (uint8_t)(u >> (24 - 8 * k)); }\n        calibrate(*b); done[index] = b;\n    }\n    return done[index];\n}\n\n} // namespace engine\n", table.c_str());
}
