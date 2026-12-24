// The Mac's window, drawn in parts as AppKit lets it, against a picture of it that is drawn whole: a part that was forgotten shows as a difference. On GNUstep: bash dev/fuzz/paint.sh [seed]
//   PaintFuzz pages <n> <of>               the mouse over every place of every page, line by line: what lights up under it must do so as a whole, and go dark again. One of `of` programs that share the lines
//   PaintFuzz <seed> <sessions> <events>   clicks, drags, the wheel, the menus, notes, presets and knobs that the host turns, at random. On a find: the last events, and two pictures in the current folder
#include "../../tests/MacWindow.h"
#include <random>
#include <set>
static std::mt19937 dice; static int n(int k) { return k > 0 ? (int)(dice() % (unsigned)k) : 0; } static bool one(int k) { return n(k) == 0; } static float unit() { return (dice() % 100001) / 100000.f; }
static std::vector<std::string> wanted; // what to pick from the next menu; without it something at random, or nothing
static BOOL popped(id me, SEL, id, NSPoint, id) {
    NSMenu* m = me;
    for (int deep = 0; deep < 4; ++deep) {
        const int count = (int)[m numberOfItems]; int i = n(count); if (deep < (int)wanted.size()) { for (i = 0; i < count && std::string([[[m itemAtIndex:i] title] UTF8String]).find(wanted[deep]); ++i) {} if (i == count) { printf("no \"%s\" in the menu\n", wanted[deep].c_str()); std::exit(2); } } else if (!count || one(4)) return YES;
        NSMenuItem* it = [m itemAtIndex:i]; if ([it hasSubmenu]) { m = [it submenu]; continue; } if (![it isSeparatorItem] && [it isEnabled]) [m performActionForItemAtIndex:i]; return YES;
    }
    return YES;
}
static NSInteger refused(id, SEL) { return 0; } // every box that asks something hears no
struct Hand { // on one window
    NSWindow* w; std::unique_ptr<Host> h = std::make_unique<Host>(); Panel* p; NSView* v; std::unique_ptr<Parts> parts; std::unique_ptr<Sheet> kept, whole; std::vector<int> held; std::vector<std::string> did;
    explicit Hand(NSWindow* on) : w(on) {
        platform::remember("Scale", 100); platform::remember("Skin", 0); platform::remember("Keyboard", 0); platform::remember("Keyboard octave", 36); p = Panel::create([w contentView], *h); v = (NSView*)p->window(); h->ins.synth.setSampleRate(48000); parts = std::make_unique<Parts>(v); sheets();
    }
    ~Hand() { parts.reset(); p->destroy(); }
    void sheets() { kept.reset(); whole.reset(); kept = std::make_unique<Sheet>(v); whole = std::make_unique<Sheet>(v); parts->fresh(*kept); }
    void tick() { NSAutoreleasePool* inner = [NSAutoreleasePool new]; parts->tick(*kept); [inner release]; }
    NSEvent* ev(NSEventType t, float x, float y, int clicks = 1) { return [NSEvent mouseEventWithType:t location:[v convertPoint:NSMakePoint(x, y) toView:nil] modifierFlags:0 timestamp:0 windowNumber:[w windowNumber] context:nil eventNumber:0 clickCount:clicks pressure:1]; }
    void click(float x, float y, int clicks = 1, bool slow = false) { [v mouseDown:ev(NSLeftMouseDown, x, y, clicks)]; if (slow) tick(); [v mouseUp:ev(NSLeftMouseUp, x, y, clicks)]; }
    void move(float x, float y) { [v mouseMoved:ev(NSMouseMoved, x, y, 0)]; }
    void leave() { [v mouseExited:ev(NSMouseMoved, 0, 0, 0)]; }
    void render(int blocks) { float l[512], r[512]; for (int i = 0; i < blocks; ++i) h->ins.synth.render(l, r, 512); }
    int differs() { NSAutoreleasePool* inner = [NSAutoreleasePool new]; parts->fresh(*whole); [inner release]; return kept->apart(*whole); }
    int rest() { // the meters have fallen, and a look. The spectrum takes its own time, and a message in the window goes after six seconds
        for (int k = 0; k < 70; ++k) tick(); int d = differs(); for (int again = 0; d && again < 40; ++again) { usleep(40000); tick(); tick(); d = differs(); } return d;
    }
    void tell(const std::string& name, const std::string& where, int d) {
        printf("FAIL  %s: %d in %d..%d x %d..%d%s\n", where.c_str(), d, kept->box[0], kept->box[2], kept->box[1], kept->box[3], did.empty() ? "" : " after:"); for (size_t k = did.size() > 14 ? did.size() - 14 : 0; k < did.size(); ++k) printf(" %s;", did[k].c_str()); if (!did.empty()) printf("\n"); fflush(stdout); kept->save(name + " in parts.png"); whole->save(name + " as a whole.png");
    }
    void random();
};
void Hand::random() {
    Synth& s = h->ins.synth; float x = unit() * 1120, y = unit() * [v bounds].size.height; if (one(6)) y = 36, x = 500 + unit() * 600; // the header has the ways to all pages
    char t[120]; auto say = [&](const char* fmt, auto... a) { snprintf(t, sizeof t, fmt, a...); did.push_back(t); }; const int what = n(20);
    if (what < 4) { say("mouse %.0f %.0f", x, y); move(x, y); }
    else if (what < 9) { say("click %.0f %.0f", x, y); click(x, y, 1, one(3)); }
    else if (what < 11) { say("drag %.0f %.0f", x, y); [v mouseDown:ev(NSLeftMouseDown, x, y)]; const float dx = (unit() - .5f) * 60, dy = (unit() - .5f) * 60; for (int k = 1 + n(8); k > 0; --k) { x += dx; y += dy; [v mouseDragged:ev(NSLeftMouseDragged, x, y)]; if (one(2)) parts->paint(*kept); if (one(4)) tick(); } [v mouseUp:ev(NSLeftMouseUp, x, y)]; }
    else if (what == 11) { say("double click %.0f %.0f", x, y); click(x, y, 2); }
    else if (what == 12) { say("right click %.0f %.0f", x, y); [v rightMouseDown:ev(NSRightMouseDown, x, y)]; }
    else if (what == 13) { say("wheel %.0f %.0f", x, y); Wheel* q = [Wheel new]; q->at = [v convertPoint:NSMakePoint(x, y) toView:nil]; q->dy = one(2) ? 1 : -1; q->soft = one(2); for (int k = 1 + n(6); k > 0; --k) [v scrollWheel:(NSEvent*)q]; [q release]; }
    else if (what == 14) { const int i = n(NumParams); const float to = one(3) ? (float)n(2) : unit(); say("the host sets %s to %.2f", kParams[i].label, to); s.set(i, to); }
    else if (what == 15) { const int i = n(kNumPresets); say("the host loads %s", kPresets[i].name); h->ins.loadPreset(i); }
    else if (what < 18) { say("a note"); VoiceInput in; in.pitchCents = 100.f * (30 + n(60)); in.gainL = in.gainR = .7f; held.push_back(s.noteOn(in)); render(1 + n(4)); }
    else if (what == 18) { say("notes off"); for (int k : held) s.noteOff(k); held.clear(); render(2); }
    else if (one(3)) { say("the controller's next or previous"); h->ins.steps += one(2) ? 1 : -1; }
    else { say("the mouse leaves"); leave(); }
    if ((int)[v bounds].size.width != kept->W || (int)[v bounds].size.height != kept->H) { say("size %.0f x %.0f", [v bounds].size.width, [v bounds].size.height); sheets(); }
    if (!one(5)) parts->paint(*kept); if (!one(3)) tick();
}
static int pages(NSWindow* w, int mine, int of) {
    struct { const char* name; std::vector<NSPoint> to; const char* menu; } const all[] = {{"Presets", {{715, 36}}}, {"Synth", {{789, 36}}}, {"a wave", {{789, 36}, {450, 140}}}, {"Unison", {{789, 36}, {336, 81}}}, {"Morph", {{940, 36}}}, {"FX", {{1005, 36}}}, {"the bands", {{1005, 36}, {792, 474}}}, {"Sequence", {{845, 36}, {156, 108}}},
        {"Arpeggiator", {{845, 36}, {328, 108}}}, {"Axechops", {{845, 36}, {558, 118}}}, {"the controller's page", {{1071, 36}}, "Map controller knobs"}};
    int bad = 0, looks = 0; Hand t(w); Synth& s = t.h->ins.synth; s.set(CMix, .6f); s.set(RvMix, .3f); s.set(EOn, 1); s.set(O2Level, .5f); s.set(MMode, 1); s.set(SeqSteps, toNorm(SeqSteps, 11)); t.click(1060, 658); t.sheets(); // with the keyboard under it
    for (auto& page : all) {
        wanted.clear(); if (page.menu) wanted.push_back(page.menu); for (auto& q : page.to) t.click(q.x, q.y); if (page.menu) t.click(1071, 36); t.leave(); t.rest(); std::set<std::vector<int>> seen; // a menu's item ticks itself off again, and the page stays
        auto look = [&](int x, int y) { // each way from one thing to the next is looked at once, with the new one lit
            if (Parts::asked.empty()) return; std::vector<int> way; for (auto& r : Parts::asked) for (double q : {r.origin.x, r.origin.y, r.size.width, r.size.height}) way.push_back((int)q); t.tick(); if (!seen.insert(way).second) return; ++looks;
            if (int d = t.differs()) if ((d = t.rest())) { ++bad; t.tell("page " + std::to_string(mine) + "-" + std::to_string(bad), std::string(page.name) + ", the mouse at " + std::to_string(x) + " " + std::to_string(y), d); t.sheets(); }
        };
        for (int y = 2 + 4 * mine; y < t.kept->H; y += 4 * of) { NSAutoreleasePool* inner = [NSAutoreleasePool new]; for (int x = 2; x < t.kept->W; x += 4) { t.move(x, y); look(x, y); } t.leave(); look(-1, y); [inner release]; }
    }
    printf("%d pages, %d looks, %d failed\n", (int)std::size(all), looks, bad); return bad > 0;
}
int main(int argc, char** argv) {
    NSAutoreleasePool* pool = [NSAutoreleasePool new]; [NSApplication sharedApplication]; auto swap = [](Class c, SEL s, IMP to) { Method m = class_getInstanceMethod(c, s); if (m) class_replaceMethod(c, s, to, method_getTypeEncoding(m)); else class_addMethod(c, s, to, "c@:@{_NSPoint=dd}@"); };
    swap([NSMenu class], @selector(popUpMenuPositioningItem:atLocation:inView:), (IMP)popped); for (Class c : {[NSSavePanel class], [NSOpenPanel class], [NSAlert class]}) swap(c, @selector(runModal), (IMP)refused);
    NSWindow* w = [[NSWindow alloc] initWithContentRect:NSMakeRect(20, 20, 1120, 780) styleMask:NSBorderlessWindowMask backing:NSBackingStoreBuffered defer:NO]; [w makeKeyAndOrderFront:nil];
    if (argc > 3 && !std::strcmp(argv[1], "pages")) return pages(w, atoi(argv[2]), std::max(1, atoi(argv[3])));
    const int first = argc > 1 ? atoi(argv[1]) : 1, sessions = argc > 2 ? atoi(argv[2]) : 1, events = argc > 3 ? atoi(argv[3]) : 1000; int bad = 0, looks = 0; long done = 0;
    for (int k = first; k < first + sessions; ++k) {
        dice.seed(k); Hand t(w);
        for (int e = 1; e <= events; ++e, ++done) { NSAutoreleasePool* inner = [NSAutoreleasePool new]; t.random(); if (e % 12 == 0) { ++looks; if (const int d = t.rest()) { ++bad; t.tell(std::to_string(k) + "-" + std::to_string(e), "seed " + std::to_string(k) + ", event " + std::to_string(e), d); t.sheets(); } t.did.clear(); } [inner release]; }
    }
    printf("%ld events, %d looks, %d failed\n", done, looks, bad); [pool release]; return bad > 0;
}
