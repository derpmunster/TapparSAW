#include <cstdio>
#include "engine/Maker.h"
using namespace engine;
int main() { for (int i = 0; i < kNumBuiltIns; ++i) { const Imprint im = builtInImprint(i); const Nature n = natureOf(im); printf("%2d %-16s held %d restless %d %.1f s body held %.2f knock %.2f breath %.2f fade %.2f\n", i + 1, im.name, n.held, n.restless, n.seconds, im.body ? im.body->held : -1, im.body ? im.body->knock : -1, im.body ? im.body->breath : -1, im.body ? im.body->fade : -1); } }
