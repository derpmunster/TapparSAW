// Opens the panel in a window, works it with synthetic mouse events and saves pictures. Runs on macOS and on GNUstep.
#include "MacWindow.h"
static int bad = 0; static void check(bool c, const char* s) { printf("%s  %s\n", c ? "PASS" : "FAIL", s); fflush(stdout); if (!c) ++bad; }
@interface HostKeys : NSView // a view of the host's that has the computer's keys: the space bar starts its song
@end
@implementation HostKeys
- (BOOL)acceptsFirstResponder { return YES; }
@end
@interface Dragged : NSObject { @public NSPasteboard* board; } // a file held over the window
@end
@implementation Dragged
- (NSPasteboard*)draggingPasteboard { return board; }
@end
int main(int argc, char** argv) {
    std::thread([] { std::this_thread::sleep_for(std::chrono::seconds(240)); printf("FAIL  the test hangs\n"); fflush(stdout); _exit(98); }).detach(); // a menu or a box that waits for a hand must not hold GitHub's machine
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
    { const float was = s.get(Variance); drag({{1062, 442}, {1062, 430}, {1062, 402}}); const float up = s.get(Variance); [v mouseDown:ev(NSLeftMouseDown, 1062, 442, 0, 2)]; [v mouseUp:ev(NSLeftMouseUp, 1062, 442, 0, 2)]; check(up > was + .1f && std::fabs(s.get(Variance) - defaultNorm(Variance)) < 1e-4f, "the Variance knob on that page turns, and a double-click sets it back"); }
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
    { // FL Studio's own ways with a knob, with a Mac's keys (1.17)
      auto turned = [&](NSUInteger held) { s.set(Cutoff, .4f); drag({{96, 400}, {96, 390}, {96, 370}}, held); return s.get(Cutoff) - .4f; }; const float plain = turned(0), fine = turned(NSCommandKeyMask), shift = turned(NSShiftKeyMask); printf("      a drag of 30 points: %.3f of the knob's way, with Command %.4f, with Shift %.4f\n", plain, fine, shift);
      check(plain > .1f && fine > .002f && fine < plain * .25f && std::fabs(fine - shift) < 1e-4f && [[v subviews] count] == 0, "Command and a drag turns a knob in fine steps, and opens no box");
      s.set(Cutoff, .3f); [v mouseDown:ev(NSLeftMouseDown, 96, 400, NSAlternateKeyMask, 1)]; [v mouseUp:ev(NSLeftMouseUp, 96, 400, NSAlternateKeyMask, 1)]; const float one = s.get(Cutoff); s.set(Cutoff, .3f); Wheel* middle = [Wheel new]; middle->at = [v convertPoint:NSMakePoint(96, 400) toView:nil]; [v otherMouseDown:(NSEvent*)middle];
      check(std::fabs(one - defaultNorm(Cutoff)) < 1e-4f && std::fabs(s.get(Cutoff) - defaultNorm(Cutoff)) < 1e-4f, "Option and a click sets a knob back, and so does the middle button"); }
    [v mouseDown:ev(NSLeftMouseDown, 96, 400, NSCommandKeyMask, 1)]; [v mouseUp:ev(NSLeftMouseUp, 96, 400, NSCommandKeyMask, 1)]; NSTextField* box = nil; for (NSUInteger i = 0; i < [[v subviews] count]; ++i) { id q = [[v subviews] objectAtIndex:i]; if ([q isKindOfClass:[NSTextField class]]) box = q; } check(box != nil, "Command+click opens a value box"); if (box) { shot("typing"); click(700, 60); pump(.1); check([[v subviews] count] == 0, "clicking away closes it"); }
    { // the keyboard under the window (since 1.6)
        click(1060, 658); pump(.1); check(std::lround([v frame].size.height) == 780, "the Keyboard button opens the keyboard under the window"); shot("keyboard");
        [v mouseDown:ev(NSLeftMouseDown, 637, 742, 0, 1)]; const int played = h.played; [v mouseUp:ev(NSLeftMouseUp, 637, 742, 0, 1)]; check(played == 60 && h.played == -1, "a click on a key plays it and lets it go");
        drag({{65, 750}, {65, 720}, {65, 690}}); check(s.wheelNow() > .99f, "the mod wheel follows the mouse"); s.setWheel(0);
        click(1060, 658); pump(.1); check(std::lround([v frame].size.height) == 672, "and the button hides it again");
    }
    { // the computer's keys: a box borrows them and gives them back to whoever had them (1.17)
        HostKeys* host = [[HostKeys alloc] initWithFrame:NSMakeRect(0, 0, 10, 10)]; [[w contentView] addSubview:host]; auto box = [&]() -> NSTextField* { for (NSUInteger i = 0; i < [[v subviews] count]; ++i) { id q = [[v subviews] objectAtIndex:i]; if ([q isKindOfClass:[NSTextField class]]) return q; } return nil; };
        auto type = [&] { [w makeFirstResponder:host]; [v mouseDown:ev(NSLeftMouseDown, 96, 400, NSCommandKeyMask, 1)]; [v mouseUp:ev(NSLeftMouseUp, 96, 400, NSCommandKeyMask, 1)]; pump(.1); return box() && [box() currentEditor] && [w firstResponder] == [box() currentEditor]; };
        bool ok = type(); click(700, 60); pump(.1); ok &= !box() && [w firstResponder] == host; check(ok, "after a typed value the keys go back to the host's view");
        ok = type(); [w makeFirstResponder:nil]; pump(.1); ok &= !box(); HostKeys* other = [[HostKeys alloc] initWithFrame:NSMakeRect(20, 0, 10, 10)]; [[w contentView] addSubview:other]; ok &= type(); [w makeFirstResponder:other]; pump(.1); ok &= !box() && [w firstResponder] == other; check(ok, "and stay where a click on the host took them");
        auto search = [&] { [w makeFirstResponder:host]; pump(.1); if (box()) [w makeFirstResponder:box()]; pump(.1); return box() && [box() currentEditor] && [w firstResponder] == [box() currentEditor]; };
        auto put = [&](const char* t) { [(NSTextView*)[box() currentEditor] insertText:[NSString stringWithUTF8String:t]]; }; auto press = [&](SEL k) { [(NSTextView*)[box() currentEditor] doCommandBySelector:k]; pump(.15); };
        { // the box itself: it stays open with its text marked, Return takes what is typed, Esc doesn't (until 1.16 it closed by itself on a real Mac)
          auto hz = [&] { return toReal(Cutoff, s.get(Cutoff)); };
          const bool open = type(); pump(.2); const bool stays = box() && [box() currentEditor]; const NSRange marked = stays ? [[box() currentEditor] selectedRange] : NSMakeRange(0, 0); const int letters = stays ? (int)[[[box() currentEditor] string] length] : 0; if (stays) { put("440"); press(@selector(insertNewline:)); }
          const float one = hz(); const bool shut = !box() && [w firstResponder] == host; printf("      a value box: %s, %s, %d of %d letters marked, 440 typed gives %.1f Hz\n", open ? "opens" : "does not open", stays ? "stays" : "closes by itself", (int)marked.length, letters, one);
          check(open && stays && letters > 0 && (int)marked.length == letters && std::fabs(one - 440) < 2 && shut, "a value can be typed"); type(); if (box()) { put("9000"); press(@selector(cancelOperation:)); } check(!box() && std::fabs(hz() - one) < .01f && [w firstResponder] == host, "and Esc leaves the old one"); }
        { // the wheel over a knob, and a preset file dropped on the window
          Wheel* turn = [Wheel new]; turn->at = [v convertPoint:NSMakePoint(96, 400) toView:nil]; turn->dy = 1; const float was = s.get(Cutoff); [v scrollWheel:(NSEvent*)turn]; pump(.1); const float up = s.get(Cutoff); turn->dy = -1; [v scrollWheel:(NSEvent*)turn]; pump(.1); check(up > was && std::fabs(s.get(Cutoff) - was) < 1e-3f, "the wheel turns a knob up and down");
          turn->dy = 0; turn->dx = 1; turn->held = NSShiftKeyMask; [v scrollWheel:(NSEvent*)turn]; pump(.1); const float fine = s.get(Cutoff); turn->dx = -1; [v scrollWheel:(NSEvent*)turn]; turn->held = 0; turn->dx = 1; pump(.1); const float back = s.get(Cutoff); [v scrollWheel:(NSEvent*)turn]; pump(.1); printf("      a turn of the wheel: %.3f of the knob's way, %.3f with Shift, which macOS turns sideways\n", up - was, fine - was); check(fine > was && fine - was < .4f * (up - was) && std::fabs(back - was) < 1e-3f && s.get(Cutoff) == back, "with Shift it goes in fine steps, and sideways alone does nothing"); [turn release];
          namespace fs = std::filesystem; const fs::path dir = fs::temp_directory_path() / "tapparsaw window test"; std::error_code e; fs::create_directories(dir, e); const std::string file = (dir / fs::u8path("\u00c4\u00e4ni testi.tapparsaw")).u8string(); s.set(Cutoff, .123f); const auto bytes = presetFile(h.ins.save(), {"Mac test", "", "", ""}); const bool wrote = writeFile(fs::u8path(file), bytes.data(), bytes.size()); s.set(Cutoff, .8f);
          Dragged* held = [Dragged new]; held->board = [NSPasteboard pasteboardWithName:@"TapparSAW test"];
#ifdef GNUSTEP
          [held->board declareTypes:[NSArray arrayWithObject:NSFilenamesPboardType] owner:nil]; [held->board setPropertyList:[NSArray arrayWithObject:[NSString stringWithUTF8String:file.c_str()]] forType:NSFilenamesPboardType];
#else
          [held->board clearContents]; [held->board writeObjects:@[[NSURL fileURLWithPath:[NSString stringWithUTF8String:file.c_str()]]]];
#endif
          const bool taken = [v performDragOperation:(id<NSDraggingInfo>)held]; pump(.2); const fs::path mine = fs::u8path(platform::documents()) / "TapparSAW" / "Presets" / "Mac test"; const bool kept = fs::exists(mine / fs::u8path("\u00c4\u00e4ni testi.tapparsaw"), e); printf("      a dropped preset: %s, \"%s\", %s\n", taken ? "taken" : "refused", h.ins.name, kept ? "in the own presets" : "not in the own presets");
          check(wrote && taken && kept && std::fabs(s.get(Cutoff) - .123f) < 1e-3f && !std::strcmp(h.ins.name, "\u00c4\u00e4ni testi"), "a preset file dropped on the window plays, and is in your presets"); fs::remove(mine / fs::u8path("\u00c4\u00e4ni testi.tapparsaw"), e); fs::remove(mine, e); fs::remove(fs::u8path(file), e); fs::remove(dir, e); [held release]; click(757, 36); pump(.1); }
#ifndef GNUSTEP
        { // Save: a category from the menu, then the name, typed over the preset's. Menus need a real Mac, GNUstep's wait for a hand
          __block int menus = 0; id watch = [[NSNotificationCenter defaultCenter] addObserverForName:NSMenuDidBeginTrackingNotification object:nil queue:nil usingBlock:^(NSNotification* n) { NSMenu* m = [n object]; ++menus; CFRunLoopPerformBlock(CFRunLoopGetMain(), kCFRunLoopCommonModes, ^{ [m performActionForItemAtIndex:0]; [m cancelTracking]; }); CFRunLoopWakeUp(CFRunLoopGetMain()); }];
          namespace fs = std::filesystem; std::error_code e; const fs::path file = fs::u8path(platform::documents()) / "TapparSAW" / "Presets" / fs::u8path("M\u00e4c testi.tapparsaw"); [w makeFirstResponder:host]; click(569, 36); pump(.3); const bool asks = box() && [box() currentEditor]; if (asks) { put("M\u00e4c testi"); press(@selector(insertNewline:)); }
          [[NSNotificationCenter defaultCenter] removeObserver:watch]; const bool there = fs::exists(file, e); printf("      Save: %d menu, %s, \"%s\", %s\n", menus, asks ? "asks for a name" : "asks nothing", h.ins.name, there ? "in the own presets" : "not in the own presets");
          check(menus == 1 && asks && there && !box() && !std::strcmp(h.ins.name, "M\u00e4c testi") && [w firstResponder] == host, "Save asks for a category and a name, and the preset is there"); fs::remove(file, e); }
#endif
        { // the search box and its keys
          click(757, 36); click(414, 36); pump(.1); const std::string was = h.ins.name; bool words = search(); if (words) { put("rubber acid"); pump(.2); press(@selector(moveDown:)); } const std::string first = h.ins.name; if (box()) press(@selector(cancelOperation:)); const std::string esc = h.ins.name;
          words &= search(); if (words) press(@selector(moveDown:)); const std::string second = h.ins.name; if (words) press(@selector(insertNewline:)); const std::string kept = h.ins.name; printf("      searched for rubber acid: Down plays \"%s\", Esc goes back to \"%s\", Down and Return keep \"%s\"\n", first.c_str(), esc.c_str(), kept.c_str());
          check(words && first == "Rubber Line" && esc == was && second == first && kept == second, "the search finds a preset, Down plays it, Esc puts the old sound back and Return keeps the new one"); click(757, 36); pump(.1); }
        { // two fingers on a trackpad: a list goes along with them, row for row, and rolls out when they leave it. A knob does not
          click(845, 36); click(558, 118); pump(.1); auto at = [&](int row) { click(150, 190 + 21 * row); pump(.05); return s.chops().chop; }; const int first = at(0), fourth = at(3); Wheel* turn = [Wheel new]; turn->soft = YES; turn->at = [v convertPoint:NSMakePoint(150, 260) toView:nil]; turn->dy = -5.25; for (int i = 0; i < 12; ++i) [v scrollWheel:(NSEvent*)turn]; pump(.1); const int now = at(0);
          printf("      two fingers up by three rows: phrase %d on top, then %d, which was the fourth (%d)\n", first, now, fourth); check(first != fourth && now == fourth, "a trackpad moves a list row for row under the fingers");
          turn->rolls = NSEventPhaseChanged; turn->dy = 5.25; for (int i = 0; i < 12; ++i) [v scrollWheel:(NSEvent*)turn]; pump(.1); const int rolled = at(0); click(757, 36); pump(.1); turn->at = [v convertPoint:NSMakePoint(96, 400) toView:nil]; const float was = s.get(Cutoff); for (int i = 0; i < 4; ++i) [v scrollWheel:(NSEvent*)turn]; pump(.1); const float left = s.get(Cutoff); turn->rolls = 0; for (int i = 0; i < 4; ++i) [v scrollWheel:(NSEvent*)turn]; pump(.1);
          printf("      the fingers off it: the list rolls back to %d, a knob moves by %.3f, and by %.3f with the fingers on it\n", rolled, left - was, s.get(Cutoff) - left); check(rolled == first && left == was && std::fabs(s.get(Cutoff) - left - .0504f) < 2e-3f, "a list rolls out, a knob stays where the fingers left it");
          turn->natural = YES; auto by = [&](float dy, bool soft) { turn->soft = soft; turn->dy = dy; const float from = s.get(Cutoff); [v scrollWheel:(NSEvent*)turn]; pump(.05); return s.get(Cutoff) - from; }; const float wheel = by(-1, false), fingers = by(-5.25f, true); click(845, 36); pump(.1); turn->at = [v convertPoint:NSMakePoint(150, 260) toView:nil]; turn->soft = NO; turn->dy = -1; [v scrollWheel:(NSEvent*)turn]; pump(.1); const int listed = at(0); turn->dy = 1; [v scrollWheel:(NSEvent*)turn]; click(757, 36); pump(.1);
          printf("      natural scrolling: the wheel up moves a knob by %.3f, fingers up by %.3f, and the list goes to phrase %d\n", wheel, fingers, listed); check(std::fabs(wheel - .03f) < 1e-3f && std::fabs(fingers - .0126f) < 1e-3f && listed == fourth, "with natural scrolling up is still up on a knob, and a list goes with the fingers"); [turn release]; }
        [w makeFirstResponder:host]; click(414, 36); pump(.1); ok = box() && [w firstResponder] == host; ok &= search(); click(420, 163); pump(.1); ok &= [w firstResponder] == host; ok &= search(); click(757, 36); pump(.1); ok &= !box() && [w firstResponder] == host;
        click(845, 36); click(558, 118); pump(.1); ok &= box() && [w firstResponder] == host; ok &= search(); click(150, 190 + 21 * 3); pump(.1); ok &= [w firstResponder] == host; check(ok, "a search box takes the keys when it is clicked, on Presets and on Axechops, and gives them back after a click elsewhere");
        ok = search(); [host removeFromSuperview]; [host release]; click(757, 36); pump(.1); ok &= !box() && [w firstResponder] == w; check(ok, "nobody gets them if that view has gone meanwhile"); [other removeFromSuperview]; [other release]; }
    { // The window draws only what has moved, and AppKit keeps the rest: one call for the box around all the parts that were asked for, and nothing gets through beside them. After a chord, a phrase and the mouse
      // it must look like one that is drawn as a whole. Until 1.16 a Mac drew all of the window for every move of the level meter
        Parts parts(v); auto render = [&] { float l[512], r[512]; for (int i = 0; i < 3; ++i) s.render(l, r, 512); }; auto ms = [] { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); };
        struct { const char* name; std::vector<NSPoint> to; } const pages[] = {{"Presets", {{715, 36}}}, {"Synth", {{789, 36}}}, {"a wave", {{789, 36}, {450, 140}}}, {"Unison", {{789, 36}, {336, 81}}}, {"Morph", {{940, 36}}}, {"FX", {{1005, 36}}}, {"the bands", {{1005, 36}, {792, 474}}}, {"Sequence", {{845, 36}, {156, 108}}}, {"Arpeggiator", {{845, 36}, {328, 108}}}, {"Axechops", {{845, 36}, {558, 118}}}};
        std::string costs, wrong, edges; s.set(CMix, .6f); s.set(RvMix, .3f); s.set(O2Level, .5f); s.set(MMode, 1); int voices[3];
        for (auto& p : pages) {
            Sheet kept(v), once(v); for (auto& q : p.to) { click(q.x, q.y); parts.paint(kept); } const bool phrase = &p == pages + 9, live = &p == pages + 5; if (phrase) click(640, 108); for (int k = 0; k < 3; ++k) { VoiceInput in; in.pitchCents = k ? 6000.f + 300 * k : 4800.f; in.gainL = in.gainR = .7f; voices[k] = s.noteOn(in); }
            double busy = 0; for (int i = 0; i < 40; ++i) { render(); const double t = ms(); parts.tick(kept); if (i > 9) busy += ms() - t; if (live) usleep(12000); }
            for (int k = 0; k < 230; ++k) { [v mouseMoved:ev(NSMouseMoved, 20 + 37 * (k * 3 % 29), 20 + 31 * (k * 3 / 29), 0, 0)]; parts.paint(kept); if (k % 20 == 0) { render(); parts.tick(kept); } } [v mouseExited:ev(NSMouseMoved, 0, 0, 0, 0)]; for (int i = 0; i < 60; ++i) { parts.tick(kept); if (live) usleep(25000); }
            const double t = ms(); parts.fresh(once); const double full = ms() - t; const int n = kept.apart(once); char line[120]; snprintf(line, sizeof line, "%s%s %.1f of %.1f", costs.empty() ? "" : ", ", p.name, busy / 30, full); costs += line; if (kept.single && argc > 1) { kept.save(argv[1] + std::string(p.name) + " in parts.png"); once.save(argv[1] + std::string(p.name) + " as a whole.png"); } // to look at
            if (kept.single) { snprintf(line, sizeof line, " %s %d (%d alone) in %d..%d x %d..%d", p.name, n, kept.single, kept.box[0], kept.box[2], kept.box[1], kept.box[3]); (n ? wrong : edges) += line; }
            if (phrase) click(728, 108); for (int k : voices) s.noteOff(k); for (int i = 0; i < 60; ++i) render(); Parts::asked.clear();
        }
        printf("      what moves while a chord sounds, in ms, and all of the page: %s\n", costs.c_str()); if (!edges.empty()) printf("      single pixels that differ:%s\n", edges.c_str()); if (!wrong.empty()) printf("      squares of pixels that differ:%s\n", wrong.c_str()); check(wrong.empty(), "on every page, drawing what changed leaves the same picture as drawing everything");
        s.set(CMix, 0); s.set(RvMix, 0); s.set(MMode, 0); click(789, 36); } [v setNeedsDisplay:YES]; pump(.1);
    { // FL's version, the VST3 and other plugins of ours may be loaded together, and Objective-C knows a class by its name alone: ours all have the plugin's own name in them
        int n = objc_getClassList(nullptr, 0), shared = 0; Class* all = (Class*)std::calloc(n, sizeof(Class)); n = std::min(n, objc_getClassList(all, n)); for (int i = 0; i < n; ++i) if (!std::strncmp(class_getName(all[i]), "TAPPARSAW", 9)) { ++shared; printf("      %s\n", class_getName(all[i])); } std::free(all); check(n > 100 && !shared, "no class of the window has a name that another plugin of ours uses"); }
    p->destroy(); check([[[w contentView] subviews] count] == 0, "closes"); for (int i = 0; i < 20; ++i) { Panel* q = Panel::create([w contentView], h); pump(.04); q->destroy(); } check(true, "20 reopenings"); pump(.2);
    printf("%d failed\n", bad); [w close]; [pool release]; return bad;
}
