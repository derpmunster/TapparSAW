// Opens NiilBongo's window, works it with synthetic mouse events and saves pictures. Runs on macOS and on GNUstep.
#import <AppKit/AppKit.h>
#include <cstdio>
#include "../../ui/MacGdi.h"
#include "../ui/DrumPanel.h"
#include "../engine/Factory.h"
using namespace nb;
static int bad = 0; static void check(bool c, const char* s) { printf("%s  %s\n", c ? "PASS" : "FAIL", s); fflush(stdout); if (!c) ++bad; }
struct Host : DrumHost { std::unique_ptr<Drums> d{new Drums}; int edits = 0, dirty = 0; Drums& drums() override { return *d; } void edit(int p, float n) override { d->set(p, n); ++edits; } void stateChanged() override { ++dirty; } void resized(int, int) override {} };
static void pump(double s) { [[NSRunLoop currentRunLoop] runUntilDate:[NSDate dateWithTimeIntervalSinceNow:s]]; }
int main(int argc, char** argv) {
    NSAutoreleasePool* pool = [NSAutoreleasePool new]; [NSApplication sharedApplication];
    NSWindow* w = [[NSWindow alloc] initWithContentRect:NSMakeRect(20, 20, 1040, 708) styleMask:NSBorderlessWindowMask backing:NSBackingStoreBuffered defer:NO]; [w makeKeyAndOrderFront:nil];
    platform::remember("Skin", argc > 2 ? atoi(argv[2]) : 0); platform::remember("Scale", 100);
    Host h; Drums& d = *h.d; d.setSampleRate(48000); { std::lock_guard<std::mutex> g(d.edit); d.kit = factoryKit(0); }
    DrumPanel* p = DrumPanel::create([w contentView], h); NSView* v = (NSView*)p->window(); check(v && [v superview], "view attached"); pump(.2);
    check(std::lround([v frame].size.width) == 1040 && std::lround([v frame].size.height) == 708, "at its own size");
    auto ev = [&](NSEventType t, float x, float y, NSUInteger mod, int clicks) { NSPoint q = [v convertPoint:NSMakePoint(x, y) toView:nil]; return [NSEvent mouseEventWithType:t location:q modifierFlags:mod timestamp:0 windowNumber:[w windowNumber] context:nil eventNumber:0 clickCount:clicks pressure:1]; };
    auto drag = [&](std::vector<NSPoint> pts) { [v mouseDown:ev(NSLeftMouseDown, pts[0].x, pts[0].y, 0, 1)]; for (auto& q : pts) [v mouseDragged:ev(NSLeftMouseDragged, q.x, q.y, 0, 1)]; [v mouseUp:ev(NSLeftMouseUp, pts.back().x, pts.back().y, 0, 1)]; };
    auto click = [&](float x, float y) { [v mouseDown:ev(NSLeftMouseDown, x, y, 0, 1)]; [v mouseUp:ev(NSLeftMouseUp, x, y, 0, 1)]; };
    auto shot = [&](const char* name) {
        pump(.1); [v display]; NSBitmapImageRep* r;
#ifdef GNUSTEP
        [v lockFocus]; r = [[[NSBitmapImageRep alloc] initWithFocusedViewRect:[v bounds]] autorelease]; [v unlockFocus];
#else
        r = [v bitmapImageRepForCachingDisplayInRect:[v bounds]]; [v cacheDisplayInRect:[v bounds] toBitmapImageRep:r];
#endif
        if (argc > 1) [[r representationUsingType:NSPNGFileType properties:[NSDictionary dictionary]] writeToFile:[NSString stringWithFormat:@"%s%s.png", argv[1], name] atomically:YES];
    };
    auto run = [&](int n) { float L[256], R[256]; float* o[2] = {L, R}; float pk = 0; for (int at = 0; at < n; at += 256) { d.render(o, 1, 256); for (float x : L) pk = std::max(pk, std::fabs(x)); } return pk; };
    auto padAt = [](int i) { return NSMakePoint(16 + (i % 4) * 116 + 54, 80 + (3 - i / 4) * 116 + 30); }; // 1.0.13: the window's grid moved with its new look
    auto tabAt = [](int i) { return NSMakePoint(492 + i * 62 + 29, 32); };   // Quick, Sound, Pad, Master, Touch, Flair
    auto knobAt = [](int i) { return NSMakePoint(492 + (i % 7) * 76 + 38, 184 + (i / 7) * 120 + 24); }; // the i-th place of a page's grid
    shot("main");
    click(padAt(2).x, padAt(2).y); check(run(4800) > .01f, "a click on a pad plays it"); shot("hit"); run(96000);
    { const float was = d.kit.pad[2].fx.character; const int dirty = h.dirty; drag({knobAt(10), {knobAt(10).x, knobAt(10).y - 20}, {knobAt(10).x, knobAt(10).y - 40}}); shot("character"); // 1.0.14, on the Quick page
      check(d.kit.pad[2].fx.character > was + .1f && h.dirty > dirty, "dragging Note/Noise moves the pad's character"); d.kit.pad[2].fx.character = was; }
    click(tabAt(1).x, tabAt(1).y); // the Sound tab (the window opens on Quick)
    { const float was = d.kit.pad[2].layer[0].tune; drag({{knobAt(1).x, knobAt(1).y + 14}, {knobAt(1).x, knobAt(1).y - 4}, {knobAt(1).x, knobAt(1).y - 34}}); check(d.kit.pad[2].layer[0].tune > was * 1.05f && h.dirty > 0, "dragging the Tune knob retunes the selected pad"); }
    click(tabAt(2).x, tabAt(2).y); shot("pad"); click(tabAt(3).x, tabAt(3).y); shot("master");
    { const float was = d.kit.master[MVolume]; drag({knobAt(20), {knobAt(20).x, knobAt(20).y + 20}, {knobAt(20).x, knobAt(20).y + 40}}); check(d.kit.master[MVolume] < was - 1 && h.edits > 0, "dragging the Volume knob tells the host"); }
    { click(tabAt(4).x, tabAt(4).y); const int was = h.edits; drag({knobAt(17), {knobAt(17).x, knobAt(17).y - 20}, {knobAt(17).x, knobAt(17).y - 40}}); shot("touch"); /* 1.0.13: the tuning row */
      check(d.kit.tuning[TuneToms] > .5f && d.kit.tuning[TuneKick] == 0 && h.edits > was, "on Touch, dragging Toms up tunes the toms and tells the host"); d.kit.tuning[TuneToms] = 0; }
    click(tabAt(1).x, tabAt(1).y);
    { char a[24], b[24]; std::snprintf(a, 24, "%s", d.kit.pad[0].name); std::snprintf(b, 24, "%s", d.kit.pad[5].name); drag({padAt(0), NSMakePoint(padAt(0).x + 20, padAt(0).y), padAt(5)}); check(!std::strcmp(d.kit.pad[5].name, a) && !std::strcmp(d.kit.pad[0].name, b), "dragging a pad onto another swaps them"); run(96000); }
    { d.played = 0; click(16 + 20, 604 + 16); pump(.1); run(48000); check(d.groove.count > 0 && d.played > 4, "Play starts the kit's own groove"); shot("groove"); click(16 + 20, 604 + 16); const uint32_t was = d.played; run(48000); check(d.played == was, "and stops it"); }
    click(460, 32); pump(.1); check(!std::strcmp(d.kit.name, "Techno") && d.groove.kit == 1, "the next kit, and its own groove with it"); shot("techno");
    p->destroy(); check([[[w contentView] subviews] count] == 0, "closes"); for (int i = 0; i < 20; ++i) { DrumPanel* q = DrumPanel::create([w contentView], h); pump(.04); q->destroy(); } check(true, "20 reopenings"); pump(.2);
    printf("%d failed\n", bad); [w close]; [pool release]; return bad;
}
