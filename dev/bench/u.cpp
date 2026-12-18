#define main bmain
#include "b.cpp"
#undef main
int main() {
  struct { const char* n; std::initializer_list<std::pair<int,float>> s; } t[] = {{"today: 7 voices", {}}, {"1 voice", {{O1Voices,1}}}, {"3", {{O1Voices,3}}}, {"16", {{O1Voices,16}}}, {"7+7 saws", {{O2Level,.8f},{O2Wave,0},{O2Voices,7}}}, {"16+16 saws", {{O1Voices,16},{O2Level,.8f},{O2Wave,0},{O2Voices,16}}}, {"16+16 everything on", {{O1Voices,16},{O2Level,.8f},{O2Voices,16},{UDrift,1},{UFollow,1},{UPhase,1},{O1Shape,3},{O2Shape,3},{O1Stack,5}}}, {"16+16 drawn", {{O1Voices,16},{O1Wave,3},{O2Wave,4},{O2Level,.8f},{O2Voices,16}}}};
  for (auto& k : t) printf("%-22s %.2f %%\n", k.n, cpu(8, k.s)); }
