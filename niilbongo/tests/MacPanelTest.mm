// Opens NiilBongo's window, works it with synthetic mouse events and saves pictures. Runs on macOS and on GNUstep.
#import <AppKit/AppKit.h>
#import <objc/runtime.h>
#include <unistd.h>
#include <algorithm>
#include <chrono>
#include <clocale>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <thread>
#include "../../ui/MacGdi.h"
#include "../ui/DrumPanel.h"
#include "../engine/Factory.h"
#include "../engine/KitFile.h"
using namespace nb;
static int bad = 0; static void check(bool c, const char* s) { printf("%s  %s\n", c ? "PASS" : "FAIL", s); fflush(stdout); if (!c) ++bad; }
struct Host : DrumHost { std::unique_ptr<Drums> d{new Drums}; int edits = 0, dirty = 0; Drums& drums() override { return *d; } void edit(int p, float n) override { d->set(p, n); ++edits; } void stateChanged() override { ++dirty; } void resized(int, int) override {} };
static const int slow = std::getenv("NB_SLOW") ? std::max(1, std::atoi(std::getenv("NB_SLOW"))) : 1; // only for niilbongo/dev/walls.sh, where everything takes many times as long
static void pump(double s) { [[NSRunLoop currentRunLoop] runUntilDate:[NSDate dateWithTimeIntervalSinceNow:s * slow]]; }
@interface HostKeys : NSView // a view of the host's that has the computer's keys: the space bar starts its song
@end
@implementation HostKeys
- (BOOL)acceptsFirstResponder { return YES; }
@end
@interface Wheel : NSObject { @public NSPoint at; CGFloat dy, dx; NSUInteger held, rolls; BOOL soft, natural; } // events that nobody can make without a mouse: only what the window asks of them
@end
@implementation Wheel
- (NSPoint)locationInWindow { return at; }
- (CGFloat)deltaY { return dy; }
- (CGFloat)scrollingDeltaY { return dy; }
- (CGFloat)deltaX { return dx; }
- (CGFloat)scrollingDeltaX { return dx; }
- (BOOL)hasPreciseScrollingDeltas { return soft; } // a trackpad
- (BOOL)isDirectionInvertedFromDevice { return natural; } // the Mac's "natural" scrolling, on from the start: it turns every number round
- (NSUInteger)modifierFlags { return held; }
- (NSUInteger)momentumPhase { return rolls; }
- (NSInteger)buttonNumber { return 2; } // the middle button
@end
@interface Dragged : NSObject { @public NSPasteboard* board; }
@end
@implementation Dragged
- (NSPasteboard*)draggingPasteboard { return board; }
@end
#ifndef GNUSTEP
@interface Ended : NSTextField { @public int times; } // counts how often its typing has ended
@end
@implementation Ended
- (void)textDidEndEditing:(NSNotification*)n { ++times; [super textDidEndEditing:n]; }
@end
// What a person's hand does with a menu and with a message: the item with this title (wherever in the menu it is), the words on a window, and its button.
static bool choose(NSMenu* m, NSString* title) { for (NSInteger i = 0; i < [m numberOfItems]; ++i) { NSMenuItem* it = [m itemAtIndex:i]; if ([it hasSubmenu]) { if (choose([it submenu], title)) return true; } else if ([[it title] hasPrefix:title]) { [m performActionForItemAtIndex:i]; return true; } } return false; }
static std::string words(NSView* v) { std::string s; if ([v isKindOfClass:[NSTextField class]]) s = std::string([[(NSTextField*)v stringValue] UTF8String]) + "\n"; for (NSView* c in [v subviews]) s += words(c); return s; }
static NSButton* button(NSView* v, NSString* title) { if ([v isKindOfClass:[NSButton class]] && [[(NSButton*)v title] isEqualToString:title]) return (NSButton*)v; for (NSView* c in [v subviews]) if (NSButton* b = button(c, title)) return b; return nil; }
#endif
int main(int argc, char** argv) {
    NSAutoreleasePool* pool = [NSAutoreleasePool new]; [NSApplication sharedApplication];
    std::thread([] { std::this_thread::sleep_for(std::chrono::seconds(240 * slow)); printf("FAIL  a menu or a message still waits for somebody\n"); fflush(stdout); _exit(1); }).detach();
    { char half[16]; setlocale(LC_ALL, "fi_FI.UTF-8"); std::snprintf(half, sizeof half, "%.1f", .5); // the whole test runs in a host that has set a language with a decimal comma: a plugin shares the C library with it
#ifdef GNUSTEP
      if (half[1] != ',') printf("      no Finnish language on this machine\n");
#else
      check(half[1] == ',', "this host writes 0,5");
#endif
    }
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
    auto box = [&]() -> NSTextField* { for (NSUInteger i = 0; i < [[v subviews] count]; ++i) if ([[[v subviews] objectAtIndex:i] isKindOfClass:[NSTextField class]]) return [[v subviews] objectAtIndex:i]; return nil; }; // for typing a value or a name
    shot("main");
    { double least = 1e9; for (int i = 0; i < 10; ++i) { [v setNeedsDisplay:YES]; const auto t = std::chrono::steady_clock::now(); [v display]; least = std::min(least, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count()); } printf("      the whole window is drawn in %.1f ms\n", least); }
    click(padAt(2).x, padAt(2).y); check(run(4800) > .01f, "a click on a pad plays it"); shot("hit"); run(96000);
    { const float was = d.kit.pad[2].fx.character; const int dirty = h.dirty; drag({knobAt(10), {knobAt(10).x, knobAt(10).y - 20}, {knobAt(10).x, knobAt(10).y - 40}}); shot("character"); // 1.0.14, on the Quick page
      check(d.kit.pad[2].fx.character > was + .1f && h.dirty > dirty, "dragging Note/Noise moves the pad's character"); d.kit.pad[2].fx.character = was; }
    click(tabAt(1).x, tabAt(1).y); // the Sound tab (the window opens on Quick)
    { const float was = d.kit.pad[2].layer[0].tune; drag({{knobAt(1).x, knobAt(1).y + 14}, {knobAt(1).x, knobAt(1).y - 4}, {knobAt(1).x, knobAt(1).y - 34}}); check(d.kit.pad[2].layer[0].tune > was * 1.05f && h.dirty > 0, "dragging the Tune knob retunes the selected pad"); }
    click(tabAt(2).x, tabAt(2).y); shot("pad");
    { auto type = [&](int knob, const char* text) { [v mouseDown:ev(NSLeftMouseDown, knobAt(knob).x, knobAt(knob).y, NSCommandKeyMask, 1)]; [v mouseUp:ev(NSLeftMouseUp, knobAt(knob).x, knobAt(knob).y, NSCommandKeyMask, 1)]; // Cmd+click opens the box
          const bool open = box(); if (open) [box() setStringValue:[NSString stringWithUTF8String:text]]; click(tabAt(2).x, tabAt(2).y); return open; };
      const PadFx was = d.kit.pad[2].fx; const bool pan = type(1, "30% left"), cutoff = type(8, "1,5"); const PadFx now = d.kit.pad[2].fx; type(8, "450");
      check(pan && cutoff && std::fabs(now.pan + .3f) < 1e-4f && std::fabs(now.cutoff - 1500) < 1 && std::fabs(d.kit.pad[2].fx.cutoff - 450) < .5f, "values typed into knobs are read as the knobs show them, with a point or a comma"); d.kit.pad[2].fx = was; }
    { // 1.0.15: a hand on a knob, as FL Studio's own knobs take it. Command and a drag for fine steps, Option and a click or the middle button to set it back; Command and a click still opens the box
      const PadFx was = d.kit.pad[2].fx; const NSPoint k = knobAt(1); float& pan = d.kit.pad[2].fx.pan; auto drag = [&](NSUInteger first, NSUInteger second) { pan = 0; [v mouseDown:ev(NSLeftMouseDown, k.x, k.y, first, 1)]; for (int i = 1; i <= 34; ++i) [v mouseDragged:ev(NSLeftMouseDragged, k.x, k.y - i, i <= 17 ? first : second, 1)]; [v mouseUp:ev(NSLeftMouseUp, k.x, k.y - 34, second, 1)]; return box() ? 9 : pan; };
      const float plain = drag(0, 0), command = drag(NSCommandKeyMask, NSCommandKeyMask), shift = drag(NSShiftKeyMask, NSShiftKeyMask), late = drag(0, NSShiftKeyMask), early = drag(NSCommandKeyMask, 0); printf("      a drag of 34 points: %.3f, with Command %.3f, with Shift %.3f, with Shift from the middle %.3f, with Command to the middle %.3f\n", plain, command, shift, late, early);
      check(std::fabs(plain - .4f) < .004f && std::fabs(command - .0667f) < .004f && std::fabs(shift - .0667f) < .004f && std::fabs(late - .2333f) < .004f && std::fabs(early - .2333f) < .004f, "a knob follows the hand: Shift or Command is six times finer, also from the middle of a drag, and nothing jumps");
      pan = .5f; [v mouseDown:ev(NSLeftMouseDown, k.x, k.y, NSAlternateKeyMask, 1)]; [v mouseUp:ev(NSLeftMouseUp, k.x, k.y, NSAlternateKeyMask, 1)]; const bool option = pan == 0 && !box(); Wheel* m = [[[Wheel alloc] init] autorelease]; m->at = [v convertPoint:k toView:nil]; pan = .5f; [v otherMouseDown:(NSEvent*)m]; const bool middle = pan == 0;
      check(option && middle, "Option and a click or the middle button set a knob back"); d.kit.pad[2].fx = was; }
    { const Pad was = d.kit.pad[2]; click(520, 86); const bool open = box(); std::string dots, fits; for (int i = 0; i < 40; ++i) { dots += "\xC3\xA4"; if (i < 11) fits += "\xC3\xA4"; } if (open) [box() setStringValue:[NSString stringWithUTF8String:dots.c_str()]]; click(tabAt(2).x, tabAt(2).y);
      check(open && fits == d.kit.pad[2].name && [NSString stringWithUTF8String:d.kit.pad[2].name] != nil, "a name too long for a pad ends with a whole letter"); d.kit.pad[2] = was; }
    // The box as a person uses it: it waits with its text marked, what is typed goes over it, Return takes it and Esc doesn't. Until 1.0.14 it closed by itself on a real Mac, as soon as it had opened.
    auto waits = [&] { pump(.3); NSText* e = box() ? [box() currentEditor] : nil; return e && [[e string] length] > 0 && [e selectedRange].length == [[e string] length]; };
    auto put = [&](const char* t, SEL end) { NSTextView* e = box() ? (NSTextView*)[box() currentEditor] : nil; if (!e) return; [e insertText:[NSString stringWithUTF8String:t]]; [e doCommandBySelector:end]; pump(.2); };
    { const Pad was = d.kit.pad[2]; auto open = [&] { [v mouseDown:ev(NSLeftMouseDown, knobAt(8).x, knobAt(8).y, NSCommandKeyMask, 1)]; [v mouseUp:ev(NSLeftMouseUp, knobAt(8).x, knobAt(8).y, NSCommandKeyMask, 1)]; return box() != nil; };
      const bool one = open(), stays = waits(); put("450", @selector(insertNewline:)); const float typed = d.kit.pad[2].fx.cutoff; printf("      a value's box: %s, %s, 450 and Return give %.0f Hz\n", one ? "opens" : "does not open", stays ? "waits" : "does not wait", typed);
      check(one && stays && !box() && std::fabs(typed - 450) < .5f, "a value can be typed over the old one, and Return takes it");
      const bool two = open() && waits(); put("9000", @selector(cancelOperation:)); check(two && !box() && d.kit.pad[2].fx.cutoff == typed, "and Esc leaves it as it was");
      click(520, 86); const bool three = box() && waits(); put("Hyv\xC3\xA4 rumpu", @selector(insertNewline:)); check(three && !box() && !std::strcmp(d.kit.pad[2].name, "Hyv\xC3\xA4 rumpu"), "a name can be typed for a pad"); d.kit.pad[2] = was; }
    { // 1.0.15: the computer's keys are the host's. A box borrows them and gives them back to whoever had them
      const Pad was = d.kit.pad[2]; HostKeys* host = [[HostKeys alloc] initWithFrame:NSMakeRect(0, 0, 10, 10)]; HostKeys* other = [[HostKeys alloc] initWithFrame:NSMakeRect(20, 0, 10, 10)]; [[w contentView] addSubview:host]; [[w contentView] addSubview:other];
      auto type = [&] { [w makeFirstResponder:host]; [v mouseDown:ev(NSLeftMouseDown, knobAt(8).x, knobAt(8).y, NSCommandKeyMask, 1)]; [v mouseUp:ev(NSLeftMouseUp, knobAt(8).x, knobAt(8).y, NSCommandKeyMask, 1)]; pump(.2); return box() && [box() currentEditor] && [w firstResponder] == [box() currentEditor]; };
      auto with = [&](id one) { pump(.1); return !box() && [w firstResponder] == one; };
      bool ok = type(); put("450", @selector(insertNewline:)); ok &= with(host); ok &= type(); put("9", @selector(cancelOperation:)); ok &= with(host); ok &= type(); click(6, 300); ok &= with(host); check(ok, "after a typed value the computer's keys go back to the host's view: Return, Esc or a click beside the box");
      ok = type(); [w makeFirstResponder:other]; ok &= with(other); check(ok, "and stay where a click on the host took them");
      ok = type(); [host removeFromSuperview]; [host release]; click(6, 300); ok &= with(w); check(ok, "nobody gets them if that view has gone meanwhile"); [other removeFromSuperview]; [other release]; d.kit.pad[2] = was; }
    { const Pad was = d.kit.pad[2]; d.kit.pad[2].fx.cutoff = 450; Wheel* turn = [Wheel new]; turn->at = [v convertPoint:knobAt(8) toView:nil]; turn->dy = 1; [v scrollWheel:(NSEvent*)turn]; const float up = d.kit.pad[2].fx.cutoff; turn->dy = -1; [v scrollWheel:(NSEvent*)turn];
      check(up > 455 && std::fabs(d.kit.pad[2].fx.cutoff - 450) < 1, "the wheel turns the knob under it, up and down");
      // 1.0.15: what macOS makes of a wheel and a trackpad
      const SoundField& f = kPadFields[5]; auto by = [&](float dy, float dx) { d.kit.pad[2].fx.cutoff = 1000; turn->dy = dy; turn->dx = dx; [v scrollWheel:(NSEvent*)turn]; return toNorm(f, d.kit.pad[2].fx.cutoff) - toNorm(f, 1000); }; // how far the knob goes, of its whole way
      const float whole = by(1, 0), sideways = by(0, 1); turn->held = NSShiftKeyMask; const float fine = by(0, 1), back = by(0, -1); turn->held = 0; turn->natural = YES; const float mouse = by(-1, 0); turn->soft = YES; const float fingers = by(-5, 0); turn->natural = NO; const float plain = by(5, 0); turn->rolls = NSEventPhaseChanged; const float rolls = by(5, 0); [turn release];
      printf("      a step of the wheel: %.3f of the knob's way, %.3f with Shift. Natural scrolling: %.3f, a trackpad's fingers %.3f, and %.3f after they have left it\n", whole, fine, mouse, fingers, rolls);
      check(fine > .001f && fine < .4f * whole && std::fabs(fine + back) < 1e-3f && sideways == 0, "with Shift, which turns a Mac's wheel sideways, it goes in fine steps, and sideways alone does nothing");
      check(std::fabs(mouse - whole) < 1e-3f && std::fabs(fingers - plain) < 1e-3f && fingers > .004f, "with natural scrolling up is still up"); check(rolls == 0, "and a knob stays where the fingers left it"); d.kit.pad[2] = was; }
    const Kit house = d.kit; namespace fs = std::filesystem; std::error_code e; const fs::path mine = fs::u8path(platform::documents()) / "NiilBongo" / "Kits";
    { const char* name = "Pudotettu \xC3\xA4\xC3\xA4ni"; Kit k = factoryKit(3); std::snprintf(k.name, sizeof k.name, "%s", name); k.kind = UserKit; const fs::path file = fs::temp_directory_path() / "niilbongo window test.niilbongo", kept = mine / fs::u8path(std::string(name) + ".niilbongo"); const bool wrote = saveKitFile(file.u8string(), k);
      Dragged* held = [Dragged new]; held->board = [NSPasteboard pasteboardWithName:@"NiilBongo test"];
#ifdef GNUSTEP
      [held->board declareTypes:[NSArray arrayWithObject:NSFilenamesPboardType] owner:nil]; [held->board setPropertyList:[NSArray arrayWithObject:[NSString stringWithUTF8String:file.u8string().c_str()]] forType:NSFilenamesPboardType];
#else
      [held->board clearContents]; [held->board writeObjects:@[[NSURL fileURLWithPath:[NSString stringWithUTF8String:file.u8string().c_str()]]]];
#endif
      const bool taken = [v performDragOperation:(id<NSDraggingInfo>)held]; pump(.2); const bool there = fs::exists(kept, e); printf("      a dropped kit: %s, \"%s\", %s\n", taken ? "taken" : "refused", d.kit.name, there ? "kept in My kits" : "not in My kits");
      check(wrote && taken && there && !std::strcmp(d.kit.name, name), "a kit file dropped on the window plays, and is kept in My kits"); fs::remove(kept, e); fs::remove(file, e); [held release]; }
#ifndef GNUSTEP // menus need a real Mac: GNUstep's wait for a hand
    { __block int menus = 0, pick = 1; id watch = [[NSNotificationCenter defaultCenter] addObserverForName:NSMenuDidBeginTrackingNotification object:nil queue:nil usingBlock:^(NSNotification* n) { NSMenu* m = [n object]; ++menus; const int at = pick; CFRunLoopPerformBlock(CFRunLoopGetMain(), kCFRunLoopCommonModes, ^{ [m performActionForItemAtIndex:at]; [m cancelTracking]; }); CFRunLoopWakeUp(CFRunLoopGetMain()); }];
      { const Pad was = d.kit.pad[2]; [v rightMouseDown:ev(NSRightMouseDown, knobAt(8).x, knobAt(8).y, 0, 1)]; const bool asks = box() && waits(); put("1,2 kHz", @selector(insertNewline:)); printf("      a knob's menu: %d menu, %s, %.0f Hz\n", menus, asks ? "asks for a value" : "asks nothing", d.kit.pad[2].fx.cutoff); check(menus == 1 && asks && !box() && std::fabs(d.kit.pad[2].fx.cutoff - 1200) < 1, "Type a value, from a knob's menu"); d.kit.pad[2] = was; }
      const char* name = "M\xC3\xA4" "c testi"; const fs::path file = mine / fs::u8path(std::string(name) + ".niilbongo"); menus = 0; pick = 4; click(300, 32); const bool asks = box() && waits(); put(name, @selector(insertNewline:)); [[NSNotificationCenter defaultCenter] removeObserver:watch];
      Kit back; const bool there = fs::exists(file, e) && loadKitFile(file.u8string(), back); printf("      Save kit as...: %d menu, %s, \"%s\", %s\n", menus, asks ? "asks for a name" : "asks nothing", d.kit.name, there ? "in My kits" : "not in My kits");
      check(menus == 1 && asks && !box() && there && !std::strcmp(d.kit.name, name) && !std::strcmp(back.name, name), "Save kit as... asks for a name, and the kit is in My kits"); fs::remove(file, e); }
    { Ended* old = [[Ended alloc] initWithFrame:NSMakeRect(0, 0, 80, 20)]; [old setStringValue:@"440"]; [[w contentView] addSubview:old]; [w makeFirstResponder:old]; const int began = old->times; [old selectText:nil]; printf("      a box's own selectText: ends the typing that has begun: %s\n", old->times > began ? "yes, so the window must not call it" : "no"); [w makeFirstResponder:nil]; [old removeFromSuperview]; [old release]; }
#endif
    { std::lock_guard<std::mutex> g(d.edit); d.kit = house; } pump(.1);
    click(tabAt(3).x, tabAt(3).y); shot("master");
    { const float was = d.kit.master[MVolume]; drag({knobAt(20), {knobAt(20).x, knobAt(20).y + 20}, {knobAt(20).x, knobAt(20).y + 40}}); check(d.kit.master[MVolume] < was - 1 && h.edits > 0, "dragging the Volume knob tells the host"); }
    { click(tabAt(4).x, tabAt(4).y); const int was = h.edits; drag({knobAt(17), {knobAt(17).x, knobAt(17).y - 20}, {knobAt(17).x, knobAt(17).y - 40}}); shot("touch"); /* 1.0.13: the tuning row */
      check(d.kit.tuning[TuneToms] > .5f && d.kit.tuning[TuneKick] == 0 && h.edits > was, "on Touch, dragging Toms up tunes the toms and tells the host"); d.kit.tuning[TuneToms] = 0; }
    click(tabAt(1).x, tabAt(1).y);
    { char a[24], b[24]; std::snprintf(a, 24, "%s", d.kit.pad[0].name); std::snprintf(b, 24, "%s", d.kit.pad[5].name); drag({padAt(0), NSMakePoint(padAt(0).x + 20, padAt(0).y), padAt(5)}); check(!std::strcmp(d.kit.pad[5].name, a) && !std::strcmp(d.kit.pad[0].name, b), "dragging a pad onto another swaps them"); run(96000); }
    { d.played = 0; click(16 + 20, 604 + 16); pump(.1); run(48000); check(d.groove.count > 0 && d.played > 4, "Play starts the kit's own groove"); shot("groove"); click(16 + 20, 604 + 16); const uint32_t was = d.played; run(48000); check(d.played == was, "and stops it"); }
    click(460, 32); pump(.1); check(!std::strcmp(d.kit.name, "Techno") && d.groove.kit == 1, "the next kit, and its own groove with it"); shot("techno");
    { // TapparSAW, the FL version and the VST3 may be loaded together, and Objective-C knows a class by its name alone
      int n = objc_getClassList(nullptr, 0), shared = 0; Class* every = (Class*)std::calloc(n, sizeof(Class)); n = std::min(n, objc_getClassList(every, n)); for (int i = 0; i < n; ++i) if (!std::strncmp(class_getName(every[i]), "TAPPARSAW", 9)) { ++shared; printf("      %s\n", class_getName(every[i])); }
      std::free(every); check(n > 100 && !shared, "no class of the window has a name that another plugin uses"); }
#ifndef GNUSTEP
    // What a Mac opens beside the window: a message, the panel to open a file, the clipboard, the Finder, another size, and a file dragged out of it.
    { static NSString* pick = nil; static int menus = 0, messages = 0, panels = 0; static std::string said;
      id watch = [[NSNotificationCenter defaultCenter] addObserverForName:NSMenuDidBeginTrackingNotification object:nil queue:nil usingBlock:^(NSNotification* n) { NSMenu* m = [n object]; ++menus; CFRunLoopPerformBlock(CFRunLoopGetMain(), kCFRunLoopCommonModes, ^{ if (!choose(m, pick)) printf("      no \"%s\" in the menu\n", [pick UTF8String]); [m cancelTracking]; }); CFRunLoopWakeUp(CFRunLoopGetMain()); }];
      NSTimer* hand = [NSTimer timerWithTimeInterval:.4 repeats:YES block:^(NSTimer*) { // whatever waits is answered: a message by its button, the panel by Cancel
          NSWindow* m = [NSApp modalWindow]; if (!m) return; if ([m isKindOfClass:[NSSavePanel class]]) { ++panels; [(NSSavePanel*)m cancel:nil]; return; }
          ++messages; said = words([m contentView]); NSButton* ok = button([m contentView], @"OK"); if (ok) [ok performClick:nil]; else [NSApp abortModal]; }];
      [[NSRunLoop currentRunLoop] addTimer:hand forMode:NSModalPanelRunLoopMode]; auto kitMenu = [&](NSString* title) { pick = title; click(300, 32); pump(.1); };
      const std::string before = platform::clipboardText(); platform::copyText("nothing of NiilBongo's"); kitMenu(@"Paste kit from text"); printf("      a message: %d, \"%s\"\n", messages, said.c_str());
      check(menus == 1 && messages == 1 && said.find("NiilBongo\n") != std::string::npos && said.find("does not hold a NiilBongo kit") != std::string::npos, "a message comes with its words, and its button closes it");
      { Kit k = factoryKit(11); std::snprintf(k.name, sizeof k.name, "Mac jaa \xC3\xA4\xC3\xA4ni"); k.kind = UserKit; { std::lock_guard<std::mutex> g(d.edit); d.kit = k; } pump(.1); kitMenu(@"Copy kit as text"); { std::lock_guard<std::mutex> g(d.edit); d.kit = house; } pump(.1); kitMenu(@"Paste kit from text");
        check(messages == 1 && !std::strcmp(d.kit.name, k.name) && !std::memcmp(d.kit.pad[4].layer, k.pad[4].layer, sizeof k.pad[4].layer), "a kit goes through the Mac's clipboard and back"); platform::copyText(before);
        const fs::path file = mine / fs::u8path(std::string(k.name) + ".niilbongo"); kitMenu(@"Share this kit"); check(messages == 1 && fs::exists(file, e), "Share this kit saves it, and shows its file in the Finder"); fs::remove(file, e); }
      { const std::string was = d.kit.name; kitMenu(@"Open a kit file"); printf("      the panel to open a file: %d\n", panels); check(panels == 1 && messages == 1 && was == d.kit.name, "the panel to open a file comes, and Cancel changes nothing"); }
      { pick = @"150 %"; click(1004, 32); pump(.2); const NSSize big = [v frame].size; run(96000); click(1.5f * (float)padAt(5).x, 1.5f * (float)padAt(5).y); const bool heard = run(4800) > .01f; pick = @"100 %"; click(1506, 48); pump(.2); printf("      at 150 %%: %.0f x %.0f\n", big.width, big.height);
        check(std::lround(big.width) == 1560 && std::lround(big.height) == 1062 && heard && std::lround([v frame].size.width) == 1040, "another size from the menu, with its pads where they are drawn"); }
      { static int began = 0, ended = 0; static std::string hangs; // the drag tells its source how it goes: the window has no use for that, the test has
        class_addMethod([v class], @selector(draggingSession:willBeginAtPoint:), imp_implementationWithBlock(^(id, NSDraggingSession* s, NSPoint) { ++began; NSArray* u = [[s draggingPasteboard] readObjectsForClasses:@[[NSURL class]] options:nil]; hangs = [u count] ? [[[u objectAtIndex:0] path] UTF8String] : ""; }), "v@:@{CGPoint=dd}");
        class_addMethod([v class], @selector(draggingSession:endedAtPoint:operation:), imp_implementationWithBlock(^(id, NSDraggingSession*, NSPoint, NSDragOperation) { ++ended; }), "v@:@{CGPoint=dd}Q");
        auto pull = [&](float x, float y) { began = ended = 0; hangs.clear(); [v mouseDown:ev(NSLeftMouseDown, x, y, 0, 1)]; [NSApp postEvent:ev(NSLeftMouseDragged, x + 30, y + 8, 0, 1) atStart:YES];
            NSEvent* m = [NSApp nextEventMatchingMask:NSLeftMouseDraggedMask untilDate:[NSDate dateWithTimeIntervalSinceNow:2] inMode:NSDefaultRunLoopMode dequeue:YES]; if (m) [v mouseDragged:m]; [NSApp postEvent:ev(NSLeftMouseUp, x + 30, y + 8, 0, 1) atStart:NO]; pump(1.5);
            const auto bytes = readFile(hangs, 64u << 20); printf("      (messages %d) dragged out: %s, began %d, ended %d, \"%s\", %zu bytes\n", messages, m ? "pulled" : "no event", began, ended, hangs.c_str(), bytes.size()); return bytes.size() > 4 ? std::string((const char*)bytes.data(), 4) : std::string(); };
        click(tabAt(2).x, tabAt(2).y); const bool sound = pull(600, 124) == "RIFF"; const fs::path first = fs::u8path(hangs); const auto was = readFile(hangs, 64u << 20); check(sound && first.extension() == ".wav", "a pad is dragged out of the window as a sound"); check(messages == 1, "let go over the window itself, it is no file to open"); /* where all of these drags end */
        { std::lock_guard<std::mutex> g(d.edit); d.setGroove(kFactoryGrooves[0].number); } pump(.1); check(pull(600, 620) == "MThd" && fs::u8path(hangs).extension() == ".mid", "and a groove as MIDI");
        { std::lock_guard<std::mutex> g(d.edit); d.kit.pad[5].fx.tune += 5; } pump(.1); const bool again = pull(600, 124) == "RIFF"; const fs::path second = fs::u8path(hangs), own = mine.parent_path() / "Dragged out"; // a song may only have noted where the first one lies
        check(again && first != second && fs::equivalent(first.parent_path(), own, e) && fs::equivalent(second.parent_path(), own, e) && readFile(first.u8string(), 64u << 20) == was, "a sound that was dragged out stays as it is when its pad is dragged once more"); fs::remove(first, e); fs::remove(second, e); }
      { const fs::path all = mine.parent_path() / "Exports" / fs::u8path(d.kit.name); fs::remove_all(all, e); int left = 0; while (NSEvent* old = [NSApp nextEventMatchingMask:NSAnyEventMask untilDate:[NSDate distantPast] inMode:NSDefaultRunLoopMode dequeue:YES]) { ++left; printf("      still waiting: event %d\n", (int)[old type]); } // the drags' last release of the mouse would close the menu at once
        const int before = menus; pick = @"Export every pad as a WAV file"; click(1004, 32); pump(.3); size_t files = 0, pads = 0; for (fs::directory_iterator it(all, e), end; !e && it != end; it.increment(e)) files += it->path().extension() == ".wav" && it->file_size() > 44;
        for (const auto& q : d.kit.pad) pads += q.layers() > 0; printf("      %zu sounds of %zu pads, %d menu, %d events before, messages %d, \"%s\"\n", files, pads, menus - before, left, messages, said.c_str()); check(pads && files == pads && messages == 1, "Export every pad as a WAV file writes them all, and shows them in the Finder"); fs::remove_all(all, e); }
      [hand invalidate]; [[NSNotificationCenter defaultCenter] removeObserver:watch]; }
#endif
    p->destroy(); check([[[w contentView] subviews] count] == 0, "closes"); for (int i = 0; i < 20; ++i) { DrumPanel* q = DrumPanel::create([w contentView], h); pump(.04); q->destroy(); } check(true, "20 reopenings"); pump(.2);
    printf("%d failed\n", bad); [w close]; [pool release]; return bad;
}
