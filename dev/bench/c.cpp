#define main bmain
#include "b.cpp"
#undef main
int main() { printf("8 notes %.2f, with compressor %.2f\n", cpu(8, {}), cpu(8, {{CMix, 1}, {C1Up, .7f}, {C2Up, .7f}, {C3Up, .7f}})); }
