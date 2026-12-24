// Opens the panel in a window, works it with synthetic mouse events and saves pictures. Runs on macOS and on GNUstep.
#import <AppKit/AppKit.h>
#import <objc/runtime.h>
#include <cstdio>
#include "../ui/MacGdi.h"
#include "../ui/Panel.h"
using namespace engine;
static int bad = 0; static void check(bool c, const char* s) { printf("%s  %s\n", c ? "PASS" : "FAIL", s); fflush(stdout); if (!c) ++bad; }
struct Host : PanelHost { Instrument ins; int edits = 0, dirty = 0, played = -1; void playNote(int n, float vel) override { played = vel > 0 ? n : -1; } Instrument& instrument() override { return ins; } void beginEdit(int) override {} void edit(int p, float n) override { ins.synth.set(p, n); ++edits; } void endEdit(int) override {} void stateChanged() override { ++dirty; } void setMulticore(bool on) override { ins.synth.setMulticore(on); } void resized(int, int) override {} bool usesPitchWheel() const override { return true; } };
static void pump(double s) { [[NSRunLoop currentRunLoop] runUntilDate:[NSDate dateWithTimeIntervalSinceNow:s]]; }
@interface HostKeys : NSView // a view of the host's that has the computer's keys: the space bar starts its song
@end
@implementation HostKeys
- (BOOL)acceptsFirstResponder { return YES; }
@end
int main(int argc, char** argv) {
    NSAutoreleasePool* pool = [NSAutoreleasePool new]; [NSApplication sharedApplication];
    NSWindow* w = [[NSWindow alloc] initWithContentRect:NSMakeRect(20, 20, 1120, 672) styleMask:NSBorderlessWindowMask backing:NSBackingStoreBuffered defer:NO]; [w makeKeyAndOrderFront:nil];
    if (argc > 2) platform::remember("Skin", atoi(argv[2]));
    platform::remember("Keyboard", 0); platform::remember("Keyboard octave", 36); // the plugins open without the keyboard until it is asked for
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
    shot("main"); Synth& s = h.ins.synth; check([[v subviews] count] == 1, "it opens on the Presets page, with its search box"); click(757, 36); check([[v subviews] count] == 0, "the Synth tab closes the search box");
    float c0 = s.get(Cutoff); drag({{96, 400}, {96, 390}, {96, 360}}); float c1 = s.get(Cutoff); check(c1 > c0 + .1f && h.edits > 0, "knob drag"); click(629, 36); check(std::fabs(s.get(Cutoff) - c0) < 1e-4f, "undo"); click(653, 36); check(std::fabs(s.get(Cutoff) - c1) < 1e-4f, "redo");
    [v mouseDown:ev(NSLeftMouseDown, 96, 400, 0, 2)]; [v mouseUp:ev(NSLeftMouseUp, 96, 400, 0, 2)]; check(std::fabs(s.get(Cutoff) - defaultNorm(Cutoff)) < 1e-4f, "double-click resets");
    click(526, 36); check(std::strcmp(h.ins.name, "Init") != 0, "next preset"); shot("preset");
    click(100, 170); std::vector<NSPoint> pts; for (int x = 40; x < 1080; x += 12) pts.push_back(NSMakePoint(x, 279 - 100 * sin(x * .012))); drag(pts); check(s.waves[0].edited && s.get(O1Wave) == 1, "drawing a wave"); shot("wave"); click(344, 94); shot("harmonics"); click(1068, 94);
    click(845, 36); drag({{105, 225}, {170, 200}, {235, 180}}); check(s.step(0).semi != 0 && s.get(SeqOn) == 1, "sequencer"); shot("sequencer");
    click(302, 114); shot("arp"); check(s.get(SeqMode) > .5f, "the arpeggiator switch"); click(184, 114); check(s.get(SeqMode) < .5f, "and back to the sequence");
    click(558, 118); shot("axechops"); check(s.chops().on == 1, "the Axechops button switches it on"); click(150, 190 + 21 * 3); check(s.chops().chop == 3, "a click on a phrase chooses it");
    { float l[512], r[512]; auto play = [&] { for (int i = 0; i < 8; ++i) s.render(l, r, 512); pump(.1); }; // the audio side takes Play at its next block
      click(640, 108); play(); check(s.chopDeckState() == Synth::kDeckPlay && s.anyActive(), "Play plays the phrase without a key"); shot("deck"); click(728, 108); play(); check(s.chopDeckState() == Synth::kDeckStop, "and Stop stops it"); }
    click(184, 114); check(s.chops().on == 0 && s.get(SeqMode) < .5f, "and the Sequence button switches it off");
    { auto load = [&](const char* n) { for (int i = 0; i < kNumPresets; ++i) if (!std::strcmp(kPresets[i].name, n)) h.ins.loadPreset(i); pump(.1); [v display]; }; const std::string was = h.ins.name; // a guitar that opens with its own lick (1.16)
      load("Funk Guitar Chops"); check(s.chops().on && s.chops().lent && chopIsLick(s.chops().chop) && [[v subviews] count] == 1, "a preset's own lick opens the list of licks"); shot("licks"); click(150, 190 + 21); check(s.chops().on && !s.chops().lent && chopIsLick(s.chops().chop), "a click takes another lick, as your own choice");
      load("Nylon Guitar"); check(s.chops().on == 1, "which stays with the next preset"); click(184, 114); load("Funk Guitar Chops"); load(was.c_str()); check(s.chops().on == 0 && [[v subviews] count] == 0, "and a lick that came with a preset leaves with it"); }
    auto at = [](int step) { return 72 + (int)(64.5 * step) - 30.f; }; drag({{1080, 156}, {900, 156}, {620, 156}, {at(7), 156}}); check(std::lround(toReal(SeqSteps, s.get(SeqSteps))) == 7, "dragging the marker shortens the pattern"); click(at(4), 156); check(std::lround(toReal(SeqSteps, s.get(SeqSteps))) == 4, "clicking a number ends it there"); [v mouseMoved:ev(NSMouseMoved, at(4), 156, 0, 0)]; shot("short"); click(757, 36);
    click(933, 36); s.set(MMode, 0); drag({{640, 330}, {700, 330}, {800, 330}}); check(std::fabs(s.get(MAmount) - .8f) < .02f && s.get(MMode) > 0, "the Morph slider switches Morph on"); click(1072, 96); check(s.get(MMode) == 1, "morph loop"); shot("morph"); click(757, 36);
    click(336, 91); s.set(O2Level, .8f); s.set(O3Level, .7f); s.set(O3Sep, 1); drag({{409, 285}, {409, 205}}); s.set(O1Stack, toNorm(O1Stack, 5)); check(toReal(O2Voices, s.get(O2Voices)) > 5, "unison page"); shot("unison"); click(1068, 94);
    click(998, 36); s.set(CMix, 1); pump(.1); shot("fx"); s.set(ChMix, 0); click(455, 103); const float lit = s.get(ChMix); click(455, 103); check(lit > .3f && s.get(ChMix) == 0, "a click on its tile switches an effect on and off"); drag({{1032, 103}, {900, 103}, {600, 103}, {300, 103}, {110, 103}}); check(s.fxOrder()[0] == FxComp && validOrder(s.fxOrder()), "dragging an effect to the front"); shot("order"); click(629, 36); check(s.fxOrder() == kFxDefault, "undo puts it back");
    drag({{60, 330}, {80, 300}, {120, 200}}); check(s.fxOrder()[0] == FxReverb && s.fxOrder()[1] == FxDistort, "an effect dropped by its title on another takes that place"); click(629, 36); check(s.fxOrder() == kFxDefault, "and undo puts it back");
    drag({{300, 140}, {600, 200}, {300, 200}}); check(s.fxOrder() == kFxDefault, "back over its own panel, nothing changes"); s.set(CMix, 0); click(757, 36);
    drag({{387, 575}, {387, 545}}); check(s.get(XTone) > .6f, "a shape knob turns"); [v mouseDown:ev(NSLeftMouseDown, 387, 575, 0, 2)]; [v mouseUp:ev(NSLeftMouseUp, 387, 575, 0, 2)]; check(std::fabs(s.get(XTone) - .5f) < 1e-3f, "and a double-click puts it back in the middle");
    [v mouseDown:ev(NSLeftMouseDown, 96, 400, NSCommandKeyMask, 1)]; NSTextField* box = nil; for (NSUInteger i = 0; i < [[v subviews] count]; ++i) { id q = [[v subviews] objectAtIndex:i]; if ([q isKindOfClass:[NSTextField class]]) box = q; } check(box != nil, "Command+click opens a value box"); if (box) { shot("typing"); click(700, 60); pump(.1); check([[v subviews] count] == 0, "clicking away closes it"); }
    { // the keyboard under the window (since 1.6)
        click(1060, 658); pump(.1); check(std::lround([v frame].size.height) == 780, "the Keyboard button opens the keyboard under the window"); shot("keyboard");
        [v mouseDown:ev(NSLeftMouseDown, 637, 742, 0, 1)]; const int played = h.played; [v mouseUp:ev(NSLeftMouseUp, 637, 742, 0, 1)]; check(played == 60 && h.played == -1, "a click on a key plays it and lets it go");
        drag({{65, 750}, {65, 720}, {65, 690}}); check(s.wheelNow() > .99f, "the mod wheel follows the mouse"); s.setWheel(0);
        click(1060, 658); pump(.1); check(std::lround([v frame].size.height) == 672, "and the button hides it again");
    }
    { // the computer's keys: a box borrows them and gives them back to whoever had them (1.17)
        HostKeys* host = [[HostKeys alloc] initWithFrame:NSMakeRect(0, 0, 10, 10)]; [[w contentView] addSubview:host]; auto box = [&]() -> NSTextField* { for (NSUInteger i = 0; i < [[v subviews] count]; ++i) { id q = [[v subviews] objectAtIndex:i]; if ([q isKindOfClass:[NSTextField class]]) return q; } return nil; };
        auto type = [&] { [w makeFirstResponder:host]; [v mouseDown:ev(NSLeftMouseDown, 96, 400, NSCommandKeyMask, 1)]; pump(.1); return box() && [box() currentEditor] && [w firstResponder] == [box() currentEditor]; };
        bool ok = type(); click(700, 60); pump(.1); ok &= !box() && [w firstResponder] == host; check(ok, "after a typed value the keys go back to the host's view");
        ok = type(); [w makeFirstResponder:nil]; pump(.1); ok &= !box(); HostKeys* other = [[HostKeys alloc] initWithFrame:NSMakeRect(20, 0, 10, 10)]; [[w contentView] addSubview:other]; ok &= type(); [w makeFirstResponder:other]; pump(.1); ok &= !box() && [w firstResponder] == other; check(ok, "and stay where a click on the host took them");
        auto search = [&] { [w makeFirstResponder:host]; pump(.1); if (box()) [w makeFirstResponder:box()]; pump(.1); return box() && [box() currentEditor] && [w firstResponder] == [box() currentEditor]; };
        [w makeFirstResponder:host]; click(414, 36); pump(.1); ok = box() && [w firstResponder] == host; ok &= search(); click(420, 163); pump(.1); ok &= [w firstResponder] == host; ok &= search(); click(757, 36); pump(.1); ok &= !box() && [w firstResponder] == host;
        click(845, 36); click(558, 118); pump(.1); ok &= box() && [w firstResponder] == host; ok &= search(); click(150, 190 + 21 * 3); pump(.1); ok &= [w firstResponder] == host; check(ok, "a search box takes the keys when it is clicked, on Presets and on Axechops, and gives them back after a click elsewhere");
        ok = search(); [host removeFromSuperview]; [host release]; click(757, 36); pump(.1); ok &= !box() && [w firstResponder] == w; check(ok, "nobody gets them if that view has gone meanwhile"); [other removeFromSuperview]; [other release]; }
    { // FL's version, the VST3 and other plugins of ours may be loaded together, and Objective-C knows a class by its name alone: ours all have the plugin's own name in them
        int n = objc_getClassList(nullptr, 0), shared = 0; Class* all = (Class*)std::calloc(n, sizeof(Class)); n = std::min(n, objc_getClassList(all, n)); for (int i = 0; i < n; ++i) if (!std::strncmp(class_getName(all[i]), "TAPPARSAW", 9)) { ++shared; printf("      %s\n", class_getName(all[i])); } std::free(all); check(n > 100 && !shared, "no class of the window has a name that another plugin of ours uses"); }
    p->destroy(); check([[[w contentView] subviews] count] == 0, "closes"); for (int i = 0; i < 20; ++i) { Panel* q = Panel::create([w contentView], h); pump(.04); q->destroy(); } check(true, "20 reopenings"); pump(.2);
    printf("%d failed\n", bad); [w close]; [pool release]; return bad;
}
