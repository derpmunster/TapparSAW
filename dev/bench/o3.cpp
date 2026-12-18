#define main bmain
#include "b.cpp"
#undef main
int main() { printf("8 notes: standard %.2f | + separation %.2f | massive: 3 saws x 7 voices, separated %.2f | 3 x 16 separated + compressor %.2f\n", cpu(8, {}), cpu(8, {{O1Sep, 1}}), cpu(8, {{O2Level,.8f},{O2Wave,0},{O2Voices,7},{O3Level,.8f},{O3Voices,7},{O1Sep,1},{O2Sep,1},{O3Sep,1}}), cpu(8, {{O1Voices,16},{O2Level,.8f},{O2Wave,0},{O2Voices,16},{O3Level,.8f},{O3Voices,16},{O1Sep,1},{O2Sep,1},{O3Sep,1},{CMix,1}})); }
