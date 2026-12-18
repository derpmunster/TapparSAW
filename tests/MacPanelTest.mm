// Opens the panel in a window, works it with synthetic mouse events and saves pictures. Runs on macOS and on GNUstep.
#import <AppKit/AppKit.h>
#include <cstdio>
#include "../ui/MacGdi.h"
#include "../ui/Panel.h"
using namespace engine;
static int bad = 0; static void check(bool c, const char* s) { printf("%s  %s\n", c ? "PASS" : "FAIL", s); fflush(stdout); if (!c) ++bad; }
struct Host : PanelHost { Instrument ins; int edits = 0, dirty = 0; Instrument& instrument() override { return ins; } void beginEdit(int) override {} void edit(int p, float n) override { ins.synth.set(p, n); ++edits; } void endEdit(int) override {} void stateChanged() override { ++dirty; } void setMulticore(bool on) override { ins.synth.setMulticore(on); } void resized(int, int) override {} bool usesPitchWheel() const override { return true; } };
static void pump(double s) { [[NSRunLoop currentRunLoop] runUntilDate:[NSDate dateWithTimeIntervalSinceNow:s]]; }
int main(int argc, char** argv) {
    NSAutoreleasePool* pool = [NSAutoreleasePool new]; [NSApplication sharedApplication];
    NSWindow* w = [[NSWindow alloc] initWithContentRect:NSMakeRect(20, 20, 1120, 672) styleMask:NSBorderlessWindowMask backing:NSBackingStoreBuffered defer:NO]; [w makeKeyAndOrderFront:nil];
    if (argc > 2) platform::remember("Skin", atoi(argv[2]));
    Host h; Panel* p = Panel::create([w contentView], h); NSView* v = (NSView*)p->window(); check(v && [v superview], "view attached"); pump(.2);
    auto ev = [&](NSEventType t, float x, float y, NSUInteger mod, int clicks) { NSPoint q = [v convertPoint:NSMakePoint(x, y) toView:nil]; return [NSEvent mouseEventWithType:t location:q modifierFlags:mod timestamp:0 windowNumber:[w windowNumber] context:nil eventNumber:0 clickCount:clicks pressure:1]; };
    auto drag = [&](std::vector<NSPoint> pts, NSUInteger mod = 0) { [v mouseDown:ev(NSLeftMouseDown, pts[0].x, pts[0].y, mod, 1)]; for (auto& q : pts) [v mouseDragged:ev(NSLeftMouseDragged, q.x, q.y, mod, 1)]; [v mouseUp:ev(NSLeftMouseUp, pts.back().x, pts.back().y, mod, 1)]; };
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
    if (argc > 2) platform::remember("Skin", atoi(argv[2]));
    shot("main"); Synth& s = h.ins.synth;
    float c0 = s.get(Cutoff); drag({{96, 400}, {96, 390}, {96, 360}}); float c1 = s.get(Cutoff); check(c1 > c0 + .1f && h.edits > 0, "knob drag"); click(710, 36); check(std::fabs(s.get(Cutoff) - c0) < 1e-4f, "undo"); click(769, 36); check(std::fabs(s.get(Cutoff) - c1) < 1e-4f, "redo");
    [v mouseDown:ev(NSLeftMouseDown, 96, 400, 0, 2)]; [v mouseUp:ev(NSLeftMouseUp, 96, 400, 0, 2)]; check(std::fabs(s.get(Cutoff) - defaultNorm(Cutoff)) < 1e-4f, "double-click resets");
    click(591, 36); check(std::strcmp(h.ins.name, "Init") != 0, "next preset"); shot("preset");
    click(100, 170); std::vector<NSPoint> pts; for (int x = 40; x < 1080; x += 12) pts.push_back(NSMakePoint(x, 279 - 100 * sin(x * .012))); drag(pts); check(s.waves[0].edited && s.get(O1Wave) == 1, "drawing a wave"); shot("wave"); click(380, 118); shot("harmonics"); click(1038, 118);
    click(870, 36); drag({{105, 225}, {170, 200}, {235, 180}}); check(s.step(0).semi != 0 && s.get(SeqOn) == 1, "sequencer"); shot("sequencer");
    drag({{1080, 144}, {800, 144}, {485, 144}}); check(std::lround(toReal(SeqSteps, s.get(SeqSteps))) == 7, "dragging the marker shortens the pattern"); click(390, 144); check(std::lround(toReal(SeqSteps, s.get(SeqSteps))) == 6, "clicking a number ends it there"); [v mouseMoved:ev(NSMouseMoved, 390, 144, 0, 0)]; shot("short"); click(1038, 118);
    click(971, 36); click(225, 118); check(s.get(MMode) == 1, "morph loop"); shot("morph"); click(1038, 118);
    click(248, 109); s.set(O2Level, .8f); s.set(O3Level, .7f); s.set(O3Sep, 1); drag({{393, 260}, {393, 180}}); s.set(O1Stack, toNorm(O1Stack, 5)); check(toReal(O2Voices, s.get(O2Voices)) > 5, "unison page"); shot("unison"); click(1038, 118);
    click(985, 522); s.set(CMix, 1); pump(.1); shot("comp"); click(1038, 118); drag({{985, 492}, {600, 492}, {30, 492}}); check(s.fxOrder()[0] == FxComp && validOrder(s.fxOrder()), "dragging an effect to the front"); shot("order"); click(710, 36); check(s.fxOrder() == kFxDefault, "undo puts it back");
    [v mouseDown:ev(NSLeftMouseDown, 96, 400, NSCommandKeyMask, 1)]; NSTextField* box = nil; for (NSUInteger i = 0; i < [[v subviews] count]; ++i) { id q = [[v subviews] objectAtIndex:i]; if ([q isKindOfClass:[NSTextField class]]) box = q; } check(box != nil, "Command+click opens a value box"); if (box) { shot("typing"); click(700, 60); pump(.1); check([[v subviews] count] == 0, "clicking away closes it"); }
    p->destroy(); check([[[w contentView] subviews] count] == 0, "closes"); for (int i = 0; i < 20; ++i) { Panel* q = Panel::create([w contentView], h); pump(.04); q->destroy(); } check(true, "20 reopenings"); pump(.2);
    printf("%d failed\n", bad); [w close]; [pool release]; return bad;
}
