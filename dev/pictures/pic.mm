#import <AppKit/AppKit.h>
#include "/home/claude/supersaw/ui/MacGdi.h"
#include "/home/claude/supersaw/ui/Panel.h"
using namespace engine;
struct Host : PanelHost { Instrument ins; Instrument& instrument() override { return ins; } void beginEdit(int) override {} void edit(int p, float n) override { ins.synth.set(p, n); } void endEdit(int) override {} void stateChanged() override {} void setMulticore(bool) override {} void resized(int, int) override {} };
int main(int argc, char** argv) { // skin, file, preset, page
    NSAutoreleasePool* pool = [NSAutoreleasePool new]; [NSApplication sharedApplication]; platform::remember("Skin", atoi(argv[1]));
    NSWindow* w = [[NSWindow alloc] initWithContentRect:NSMakeRect(20, 20, 1120, 672) styleMask:NSBorderlessWindowMask backing:NSBackingStoreBuffered defer:NO]; [w makeKeyAndOrderFront:nil];
    Host h; bool ok = false; for (int i = 0; i < kNumPresets; ++i) if (!strcmp(kPresets[i].name, argv[3])) { h.ins.loadPreset(i); ok = true; } if (!ok) return 3; const std::string page = argc > 4 ? argv[4] : "";
    Panel* p = Panel::create([w contentView], h); NSView* v = (NSView*)p->window();
    auto ev = [&](NSEventType t, float x, float y) { return [NSEvent mouseEventWithType:t location:[v convertPoint:NSMakePoint(x, y) toView:nil] modifierFlags:0 timestamp:0 windowNumber:[w windowNumber] context:nil eventNumber:0 clickCount:1 pressure:1]; };
    auto click = [&](float x, float y) { [v mouseDown:ev(NSLeftMouseDown, x, y)]; [v mouseUp:ev(NSLeftMouseUp, x, y)]; }; auto run = [&](double s) { [[NSRunLoop currentRunLoop] runUntilDate:[NSDate dateWithTimeIntervalSinceNow:s]]; }; NSPoint over = {96, 400};
    if (page == "unison") { click(248, 109); over = NSMakePoint(649, 170); } if (page == "seq") { click(870, 36); over = NSMakePoint(620, 145); } if (page == "morph") { click(971, 36); over = NSMakePoint(700, 420); } if (page == "comp") { click(985, 522); over = NSMakePoint(290, 340); }
    if (page == "wave") { click(60, 170); Wave q; for (int i = 0; i < kPoints; ++i) { const float a = 6.2831853f * i / kPoints; q[i] = .6f * std::sin(a) + .28f * std::sin(3 * a + .4f) + .14f * std::sin(5 * a); } h.ins.synth.waves[0].set(q); ++h.ins.revision; over = NSMakePoint(400, 250); }
    h.ins.synth.setSampleRate(48000); VoiceInput n; n.gainL = n.gainR = .7f; for (float k : {48.f, 60.f, 64.f}) { n.pitchCents = k * 100; h.ins.synth.noteOn(n); } std::vector<float> L(48000), R(L); h.ins.synth.render(L.data(), R.data(), 48000); run(.3);
    [v mouseMoved:ev(NSMouseMoved, over.x, over.y)]; run(.2); h.ins.synth.render(L.data(), R.data(), 4000); run(.1); [v display]; [v lockFocus]; NSBitmapImageRep* r = [[NSBitmapImageRep alloc] initWithFocusedViewRect:[v bounds]]; [v unlockFocus];
    [[r representationUsingType:NSPNGFileType properties:[NSDictionary dictionary]] writeToFile:[NSString stringWithUTF8String:argv[2]] atomically:YES]; [pool release]; return 0;
}
