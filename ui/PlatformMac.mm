// The macOS side of the window. Built without ARC. Also builds on GNUstep, which is how it is tested on Linux.
#ifndef _WIN32
#import <AppKit/AppKit.h>
#ifndef GNUSTEP
#import <AudioToolbox/AudioToolbox.h>
#import <CoreMIDI/CoreMIDI.h>
#include <objc/runtime.h> // sel_isEqual()
#else
@interface NSObject (Trackpad) // GNUstep knows no trackpad. The test's own events do
- (BOOL)hasPreciseScrollingDeltas;
- (BOOL)isDirectionInvertedFromDevice;
- (CGFloat)scrollingDeltaX;
- (CGFloat)scrollingDeltaY;
@end
#endif
#include <atomic>
#include <chrono>
#include "../engine/Controllers.h"
#include "MacGdi.h"
#include "Platform.h"
#include "Fonts.h"

// Objective-C classes are global to the process, and the FL and VST3 versions may be loaded together.
#ifndef TAPPARSAW_VIEW
#define TAPPARSAW_VIEW TapparSAWView
#endif
#define JOIN2(a, b) a##b
#define JOIN(a, b) JOIN2(a, b)
#define TAPPARSAW_FIELD JOIN(TAPPARSAW_VIEW, Field)
#define TAPPARSAW_SEARCH JOIN(TAPPARSAW_VIEW, Search) // until 1.16 this one had the same name in every plugin of ours: with two of them loaded, one's search box ran the other's code

static std::string u8(NSString* s) { const char* c = [s UTF8String]; return c ? c : ""; }
static std::wstring wideOf(NSString* s) { std::wstring r; const NSUInteger n = [s length]; for (NSUInteger i = 0; i < n; ++i) { uint32_t c = [s characterAtIndex:i]; if (c >= 0xD800 && c < 0xDC00 && i + 1 < n) c = 0x10000 + ((c - 0xD800) << 10) + ([s characterAtIndex:++i] - 0xDC00); r += (wchar_t)c; } return r; }

// Hands an event to the panel. The host may close the window while a menu or a question of ours is open (PanelGone, Platform.h): then there is nothing left to do.
template <class Call> static void hand(PanelEvents* ev, Call call) { if (!ev) return; try { call(*ev); } catch (const PanelGone&) {} catch (...) {} } // nor may a mistake of ours end the program it is in

@interface TAPPARSAW_VIEW : NSView { @public PanelEvents* ev; int chosen; PanelWindow::Cursor shape; NSTimer* timer; NSTrackingArea* area; id before; }
- (void)pick:(id)sender;
- (void)tick:(NSTimer*)t;
- (BOOL)ours;
- (void)look;
- (void)giveBack;
- (void)quiet;
@end

// Marked letters and the caret come from a text view that the window lends to whichever box is in use, in the system's colours: on a light Mac a pale ground under our white letters, and a black caret on our dark field (until 1.16).
// Ours while a box of ours has it, and what was there afterwards, because the host's own boxes may be lent the same one.
struct Lent {
    NSTextView* view; NSDictionary* marked; NSColor* caret; // all empty at first: Objective-C clears what it makes
    void ink(NSTextField* f) {
        NSTextView* t = (NSTextView*)[f currentEditor]; if (view || ![t isKindOfClass:[NSTextView class]] || ![f drawsBackground]) return;
        view = [t retain]; marked = [[t selectedTextAttributes] retain]; caret = [[t insertionPointColor] retain]; [t setInsertionPointColor:[f textColor]];
        [t setSelectedTextAttributes:[NSDictionary dictionaryWithObjectsAndKeys:[f textColor], NSBackgroundColorAttributeName, [f backgroundColor], NSForegroundColorAttributeName, nil]];
    }
    void back() { if (!view) return; if (marked) [view setSelectedTextAttributes:marked]; if (caret) [view setInsertionPointColor:caret]; [marked release]; [caret release]; [view release]; view = nil; marked = nil; caret = nil; }
};

// the box for typing a value
@interface TAPPARSAW_FIELD : NSTextField { @public PanelEvents* ev; Lent lent; }
@end
@implementation TAPPARSAW_FIELD
- (BOOL)becomeFirstResponder { const BOOL ok = [super becomeFirstResponder]; if (ok) lent.ink(self); return ok; }
- (void)dealloc { lent.back(); [super dealloc]; }
- (void)report:(NSNumber*)ok { hand(ev, [&](PanelEvents& p) { p.onTyped([ok boolValue]); }); }
- (void)textDidEndEditing:(NSNotification*)n {
    const int why = [[[n userInfo] objectForKey:@"NSTextMovement"] intValue]; lent.back(); [super textDidEndEditing:n];
    [self performSelector:@selector(report:) withObject:[NSNumber numberWithBool:why == NSReturnTextMovement] afterDelay:0]; // not from inside its own event
}
- (void)cancelOperation:(id)sender { (void)sender; [self performSelector:@selector(report:) withObject:[NSNumber numberWithBool:NO] afterDelay:0]; }
- (BOOL)control:(NSControl*)c textView:(NSTextView*)t doCommandBySelector:(SEL)s { (void)c; (void)t; if (!sel_isEqual(s, @selector(cancelOperation:))) return NO; [self cancelOperation:nil]; return YES; } // Esc: the text view asks here first, and might have a use of its own for it
@end

// the search box of the preset browser: stays open, hands the keys for moving to the panel
@interface TAPPARSAW_SEARCH : NSTextField { @public PanelEvents* ev; Lent lent; }
@end
@implementation TAPPARSAW_SEARCH
- (BOOL)becomeFirstResponder { const BOOL ok = [super becomeFirstResponder]; if (ok) lent.ink(self); return ok; }
- (void)dealloc { lent.back(); [super dealloc]; }
- (void)textDidEndEditing:(NSNotification*)n { lent.back(); [super textDidEndEditing:n]; }
- (void)report:(NSNumber*)k { hand(ev, [&](PanelEvents& p) { p.onKey([k intValue]); }); }
- (BOOL)control:(NSControl*)c textView:(NSTextView*)t doCommandBySelector:(SEL)s {
    (void)c; (void)t; int k = 0;
    auto is = [s](SEL a) { return sel_isEqual(s, a); };
    if (is(@selector(moveUp:))) k = PanelEvents::Up; else if (is(@selector(moveDown:))) k = PanelEvents::Down; else if (is(@selector(insertNewline:))) k = PanelEvents::Enter;
    else if (is(@selector(cancelOperation:))) k = PanelEvents::Escape; else if (is(@selector(pageUp:)) || is(@selector(scrollPageUp:))) k = PanelEvents::PageUp; else if (is(@selector(pageDown:)) || is(@selector(scrollPageDown:))) k = PanelEvents::PageDown;
    if (!k) return NO;
    [self performSelector:@selector(report:) withObject:[NSNumber numberWithInt:k] afterDelay:0]; return YES; // not from inside its own event
}
@end

@implementation TAPPARSAW_VIEW
- (BOOL)isFlipped { return YES; }
- (BOOL)isOpaque { return YES; }
- (BOOL)acceptsFirstMouse:(NSEvent*)e { (void)e; return YES; }
- (BOOL)mouseDownCanMoveWindow { return NO; }
- (void)drawRect:(NSRect)r { // only the part that AppKit asks for (1.17)
    if (!ev) return; Gdiplus::Graphics g; const int x = (int)std::floor(r.origin.x), y = (int)std::floor(r.origin.y); const Area part{x, y, (int)std::ceil(r.origin.x + r.size.width) - x, (int)std::ceil(r.origin.y + r.size.height) - y};
    [NSGraphicsContext saveGraphicsState]; hand(ev, [&](PanelEvents& p) { p.onPaintPart(g, part); }); [NSGraphicsContext restoreGraphicsState]; }
- (void)tick:(NSTimer*)t { (void)t; [self look]; hand(ev, [](PanelEvents& p) { p.onTimer(); }); }
// Whoever has the keys, a view of the host's as a rule, gets them back when one of our boxes is done with them (1.17). Until 1.16 the host's window itself got them, and a host whose view listens for the space bar went without
// until the next click. `before` may be gone by then: it is only compared with the views that are there, never used before it is found.
static BOOL holds(NSView* v, id one) { if ((id)v == one) return YES; for (NSUInteger i = 0; i < [[v subviews] count]; ++i) if (holds([[v subviews] objectAtIndex:i], one)) return YES; return NO; }
- (BOOL)ours { id r = [[self window] firstResponder]; if (![r isKindOfClass:[NSText class]]) return NO; id d = [(NSText*)r delegate]; return [d isKindOfClass:[TAPPARSAW_FIELD class]] || [d isKindOfClass:[TAPPARSAW_SEARCH class]]; } // the text view that a window lends to the box in use
- (void)look { id r = [[self window] firstResponder]; if ([self ours]) return; before = [r isKindOfClass:[NSView class]] && ![r isKindOfClass:[NSText class]] ? r : nil; }
- (void)giveBack { NSView* top = self; while ([top superview]) top = [top superview]; [[self window] makeFirstResponder:before && holds(top, before) ? before : nil]; }
- (void)pick:(id)sender { chosen = (int)[sender tag]; }
- (void)quiet { ev = nullptr; [timer invalidate]; timer = nil; }
#ifdef GNUSTEP // has no tracking areas; hovering is not part of the test
- (void)updateTrackingAreas {}
#else
- (void)updateTrackingAreas {
    if (area) { [self removeTrackingArea:area]; [area release]; }
    area = [[NSTrackingArea alloc] initWithRect:[self bounds] options:NSTrackingMouseEnteredAndExited | NSTrackingMouseMoved | NSTrackingActiveAlways | NSTrackingInVisibleRect owner:self userInfo:nil]; [self addTrackingArea:area]; [super updateTrackingAreas];
}
#endif
- (void)dealloc { [area release]; [super dealloc]; }
- (NSPoint)at:(NSEvent*)e { return [self convertPoint:[e locationInWindow] fromView:nil]; }
- (void)mouseDown:(NSEvent*)e {
    const NSPoint p = [self at:e]; const NSUInteger f = [e modifierFlags]; if (!ev) return;
    if (f & NSControlKeyMask) { hand(ev, [&](PanelEvents& q) { q.onRight(p.x, p.y); }); return; } // Control+click is a right-click on a Mac
    const bool twice = [e clickCount] == 2; hand(ev, [&](PanelEvents& q) { if (!(f & NSAlternateKeyMask) || !q.onReset(p.x, p.y)) q.onDown(p.x, p.y, f & NSShiftKeyMask, f & NSCommandKeyMask, twice); });
}
- (void)otherMouseDown:(NSEvent*)e { const NSPoint p = [self at:e]; if ([e buttonNumber] == 2) hand(ev, [&](PanelEvents& q) { q.onReset(p.x, p.y); }); }
- (void)mouseDragged:(NSEvent*)e { const NSPoint p = [self at:e]; if (ev) ev->onMove(p.x, p.y, [e modifierFlags] & (NSShiftKeyMask | NSCommandKeyMask)); }
- (void)mouseMoved:(NSEvent*)e { [self mouseDragged:e]; }
- (void)mouseUp:(NSEvent*)e { (void)e; hand(ev, [](PanelEvents& p) { p.onUp(); }); }
- (void)mouseExited:(NSEvent*)e { (void)e; if (ev) ev->onLeave(); [[NSCursor arrowCursor] set]; }
- (void)rightMouseDown:(NSEvent*)e { const NSPoint p = [self at:e]; hand(ev, [&](PanelEvents& q) { q.onRight(p.x, p.y); }); }
- (void)scrollWheel:(NSEvent*)e {
    const NSPoint p = [self at:e]; if (!ev) return; const bool fine = [e modifierFlags] & (NSShiftKeyMask | NSCommandKeyMask); float d = (float)[e deltaY], across = (float)[e deltaX];
    if ([e respondsToSelector:@selector(hasPreciseScrollingDeltas)] && [e hasPreciseScrollingDeltas]) { // a trackpad: many small steps, in points
        if (!fine && ev->onScroll(p.x, p.y, (float)[e scrollingDeltaY])) return;
        if ([e momentumPhase] != NSEventPhaseNone) return; // the fingers are off it, and the page would roll on for a while: a list may, a knob stays where it was left (until 1.16 it went on turning)
        d = (float)[e scrollingDeltaY] * .08f; across = (float)[e scrollingDeltaX] * .08f;
    }
    if (fine && std::fabs(across) > std::fabs(d)) d = across; // with Shift held macOS turns the wheel sideways, and fine steps never came (until 1.16)
    if ([e respondsToSelector:@selector(isDirectionInvertedFromDevice)] && [e isDirectionInvertedFromDevice] && !ev->onScroll(p.x, p.y, 0)) d = -d; // "natural" scrolling is for pages: a knob goes up when the fingers or the wheel go up (until 1.16 it went down)
    if ((d = std::clamp(d, -3.f, 3.f))) ev->onWheel(p.x, p.y, d, fine);
}
- (NSDragOperation)draggingEntered:(id<NSDraggingInfo>)s { (void)s; return NSDragOperationCopy; }
- (BOOL)performDragOperation:(id<NSDraggingInfo>)s {
#ifdef GNUSTEP
    NSArray* f = [[s draggingPasteboard] propertyListForType:NSFilenamesPboardType]; if (!ev || ![f count]) return NO; const std::string path = u8([f objectAtIndex:0]); hand(ev, [&](PanelEvents& p) { p.onDrop(path); }); return YES;
#else
    NSArray* f = [[s draggingPasteboard] readObjectsForClasses:@[[NSURL class]] options:@{NSPasteboardURLReadingFileURLsOnlyKey: @YES}]; if (!ev || ![f count]) return NO; const std::string path = u8([[f objectAtIndex:0] path]); hand(ev, [&](PanelEvents& p) { p.onDrop(path); }); return YES;
#endif
}
@end

class MacPanel : public PanelWindow {
public:
    MacPanel(NSView* parent, int w, int h, PanelEvents& e) {
        view = [[TAPPARSAW_VIEW alloc] initWithFrame:NSMakeRect(0, 0, w, h)]; view->ev = &e;
#ifdef GNUSTEP
        [view registerForDraggedTypes:[NSArray arrayWithObject:NSFilenamesPboardType]];
#else
        [view registerForDraggedTypes:@[NSPasteboardTypeFileURL]];
#endif
        if (parent) [parent addSubview:view];
        // "common modes" keeps meters moving while a menu is open or a knob is held
        view->timer = [NSTimer timerWithTimeInterval:1 / 30. target:view selector:@selector(tick:) userInfo:nil repeats:YES]; [[NSRunLoop currentRunLoop] addTimer:view->timer forMode:NSRunLoopCommonModes]; [view updateTrackingAreas];
    }
    ~MacPanel() override {
        *life = false;
#ifndef GNUSTEP
        [menu cancelTracking];
#endif
        typeEnd(); searchEnd(); [NSObject cancelPreviousPerformRequestsWithTarget:view]; [view quiet]; [view removeFromSuperview]; [view release]; }
    void* native() const override { return view; }
    void redraw() override { [view setNeedsDisplay:YES]; }
    void redrawArea(const Area& a) override { [view setNeedsDisplayInRect:NSMakeRect(a.x, a.y, a.w, a.h)]; }
    void capture(bool) override {} // AppKit keeps sending drags to the view that was pressed
    void cursor(Cursor c) override { if (c == view->shape && c == Arrow) return; view->shape = c; [(c == Hand ? [NSCursor pointingHandCursor] : c == Cross ? [NSCursor crosshairCursor] : c == Sides ? [NSCursor resizeLeftRightCursor] : c == Move || c == Corner ? [NSCursor openHandCursor] : [NSCursor arrowCursor]) set]; }
    void resize(int w, int h) override { [view setFrameSize:NSMakeSize(w, h)]; redraw(); }
    int popup(const std::vector<MenuItem>& items, int x, int y) override {
        NSMenu* m = build(items); TAPPARSAW_VIEW* v = view; v->chosen = 0; [v retain]; menu = m; const auto here = life;
        [m popUpMenuPositioningItem:nil atLocation:NSMakePoint(x, y) inView:v];
        const int r = v->chosen; [v release]; if (!*here) throw PanelGone(); menu = nil; return r;
    }
    NSMenu* build(const std::vector<MenuItem>& items) {
        NSMenu* m = [[[NSMenu alloc] initWithTitle:@""] autorelease]; [m setAutoenablesItems:NO];
        for (auto& i : items) {
            if (i.separator) { [m addItem:[NSMenuItem separatorItem]]; continue; }
            NSMenuItem* it = [[[NSMenuItem alloc] initWithTitle:Gdiplus::nsText(i.text.c_str()) action:i.sub.empty() ? @selector(pick:) : (SEL)0 keyEquivalent:@""] autorelease];
            [it setTarget:view]; [it setTag:i.id]; [it setState:i.checked ? NSOnState : NSOffState]; [it setEnabled:!i.grayed]; [m addItem:it]; if (i.tint) { NSImage* s = [[[NSImage alloc] initWithSize:NSMakeSize(11, 11)] autorelease]; [s lockFocus]; [[NSColor colorWithCalibratedRed:(i.tint >> 16 & 255) / 255. green:(i.tint >> 8 & 255) / 255. blue:(i.tint & 255) / 255. alpha:1] set]; NSRectFill(NSMakeRect(0, 0, 11, 11)); [s unlockFocus]; [it setImage:s]; } if (!i.sub.empty()) [m setSubmenu:build(i.sub) forItem:it];
        }
        return m;
    }
    void fieldColours(uint32_t words, uint32_t ground) override { inkWords = words; inkGround = ground; inked = true; }
    void ink(NSTextField* f, int h) { // the window's own typeface and colours
        static Gdiplus::FontFamily* const face = new Gdiplus::FontFamily(L"IBMPlexSansCond-Medium", kFontMedium, kFontMediumSize); NSFont* own = face->make(h * 13 / 22.f, false); [f setFont:own ? own : [NSFont systemFontOfSize:h * 12 / 22.]]; if (!inked) return;
        auto c = [](uint32_t v) { return Gdiplus::Color(255, v >> 16 & 255, v >> 8 & 255, v & 255).ns(); }; [f setTextColor:c(inkWords)]; [f setBackgroundColor:c(inkGround)]; [f setBordered:NO]; [f setBezeled:NO]; [f setDrawsBackground:YES]; [f setFocusRingType:NSFocusRingTypeNone];
    }
    void oneLine(NSTextField* f, int x, int y, int w, int h) { if (!inked) return; const int line = std::min(h, (int)std::ceil([[f cell] cellSize].height)); [f setFrame:NSMakeRect(x, y + (h - line) / 2, w, line)]; } // in the middle of the panel's own field: it writes at its top
    void typeStart(const std::wstring& t, int x, int y, int w, int h) override {
        typeEnd(); [view look]; box = [[TAPPARSAW_FIELD alloc] initWithFrame:NSMakeRect(x, y, w, h)]; box->ev = view->ev; ink(box, h); oneLine(box, x, y, w, h); [box setDelegate:(id)box]; [box setAlignment:NSCenterTextAlignment]; [box setStringValue:Gdiplus::nsText(t.c_str())]; [view addSubview:box]; [[view window] makeFirstResponder:box];
        [[box currentEditor] selectAll:nil]; [NSObject cancelPreviousPerformRequestsWithTarget:box]; // not the box's own selectText:, which on a real Mac first ends the typing that has just begun. Until 1.16 it was there: the box closed at once, and no value or name could be typed
    }
    void searchStart(const std::wstring& t, int x, int y, int w, int h, const std::wstring& cue) override {
        searchEnd(); search = [[TAPPARSAW_SEARCH alloc] initWithFrame:NSMakeRect(x, y, w, h)]; search->ev = view->ev; [search setDelegate:(id)search]; ink(search, h); oneLine(search, x, y, w, h);
        [search setStringValue:Gdiplus::nsText(t.c_str())]; [view addSubview:search]; if (cue.empty()) return;
        if (!inked) { [[search cell] setPlaceholderString:Gdiplus::nsText(cue.c_str())]; return; }
        auto faint = [&](int k) { return (BYTE)(((inkWords >> k & 255) * 3 + (inkGround >> k & 255) * 2) / 5); }; // the system's own grey is for a white field: on a light Mac nobody could read it on ours (until 1.16)
        NSDictionary* look = [NSDictionary dictionaryWithObjectsAndKeys:[search font], NSFontAttributeName, Gdiplus::Color(255, faint(16), faint(8), faint(0)).ns(), NSForegroundColorAttributeName, nil];
        [[search cell] setPlaceholderAttributedString:[[[NSAttributedString alloc] initWithString:Gdiplus::nsText(cue.c_str()) attributes:look] autorelease]];
    }
    std::wstring searchText() const override { NSText* now = search ? [search currentEditor] : nil; return now ? wideOf([now string]) : search ? wideOf([search stringValue]) : L""; }
    void searchBlur() override { if (search && [search currentEditor] && [[view window] firstResponder] == [search currentEditor]) [view giveBack]; }
    void searchEnd() override {
        if (!search) return; searchBlur(); TAPPARSAW_SEARCH* s = search; search = nil; s->ev = nullptr; [NSObject cancelPreviousPerformRequestsWithTarget:s]; [s setDelegate:nil]; [s removeFromSuperview]; [s release];
    }
    std::wstring typeEnd() override {
        if (!box) return L"";
        TAPPARSAW_FIELD* b = box; box = nil; b->ev = nullptr; const std::wstring t = wideOf([b stringValue]); [NSObject cancelPreviousPerformRequestsWithTarget:b]; if ([view ours] || [[view window] firstResponder] == [view window]) [view giveBack]; [NSObject cancelPreviousPerformRequestsWithTarget:b]; [b setDelegate:nil]; [b removeFromSuperview]; [b release]; return t;
    }
    static NSArray* types(const std::vector<std::string>& e) { NSMutableArray* a = [NSMutableArray array]; for (auto& s : e) [a addObject:[NSString stringWithUTF8String:s.c_str()]]; return a; }
    std::string askOpen(const std::vector<std::string>& ext) override {
        NSOpenPanel* p = [NSOpenPanel openPanel]; [p setAllowedFileTypes:types(ext)]; [p setAllowsMultipleSelection:NO]; [p setCanChooseDirectories:NO];
        return wait([&] { return [p runModal] == NSFileHandlingPanelOKButton && [p URL] ? u8([[p URL] path]) : std::string(); });
    }
    std::string askSave(const std::string& folder, const std::string& name, const std::string& ext) override {
        NSSavePanel* p = [NSSavePanel savePanel]; [p setAllowedFileTypes:types({ext})]; [p setDirectoryURL:[NSURL fileURLWithPath:[NSString stringWithUTF8String:folder.c_str()]]]; [p setNameFieldStringValue:[NSString stringWithUTF8String:name.c_str()]];
        return wait([&] { return [p runModal] == NSFileHandlingPanelOKButton && [p URL] ? u8([[p URL] path]) : std::string(); });
    }
    void message(const wchar_t* t) override { NSAlert* a = [[[NSAlert alloc] init] autorelease]; [a setMessageText:@"TapparSAW"]; [a setInformativeText:Gdiplus::nsText(t)]; [a addButtonWithTitle:@"OK"]; wait([&] { return (int)[a runModal]; }); }
private:
    // While one of these is open the host's own events go on, so it may close the window, and delete this object, before the answer comes.
    std::shared_ptr<bool> life = std::make_shared<bool>(true); NSMenu* menu = nil;
    template <class Ask> auto wait(Ask ask) -> decltype(ask()) { const auto here = life; auto r = ask(); if (!*here) throw PanelGone(); return r; }
    TAPPARSAW_VIEW* view; TAPPARSAW_FIELD* box = nil; TAPPARSAW_SEARCH* search = nil; uint32_t inkWords = 0, inkGround = 0; bool inked = false;
};
std::unique_ptr<PanelWindow> PanelWindow::open(void* parent, int w, int h, PanelEvents& e) { return std::make_unique<MacPanel>((NSView*)parent, w, h, e); }

#ifdef GNUSTEP
std::unique_ptr<Microphone> Microphone::start() { return nullptr; }
#else
class MacMic : public Microphone {
public:
    bool begin() {
        AudioStreamBasicDescription f{}; f.mSampleRate = 44100; f.mFormatID = kAudioFormatLinearPCM; f.mFormatFlags = kLinearPCMFormatFlagIsSignedInteger | kLinearPCMFormatFlagIsPacked; f.mBitsPerChannel = 16; f.mChannelsPerFrame = 1; f.mFramesPerPacket = 1; f.mBytesPerFrame = f.mBytesPerPacket = 2;
        if (AudioQueueNewInput(&f, got, this, nullptr, nullptr, 0, &q) != noErr) { q = nullptr; return false; }
        for (int i = 0; i < 3; ++i) { AudioQueueBufferRef b; if (AudioQueueAllocateBuffer(q, 4410, &b) != noErr) return false; AudioQueueEnqueueBuffer(q, b, 0, nullptr); }
        return AudioQueueStart(q, nullptr) == noErr;
    }
    ~MacMic() override { stop(); }
    size_t recorded() const override { return count; }
    const int16_t* data() const override { return take.data(); }
    bool full() const override { return count >= take.size(); }
    void stop() override { if (!q) return; done = true; AudioQueueStop(q, true); AudioQueueDispose(q, true); q = nullptr; }
private:
    static void got(void* me, AudioQueueRef q, AudioQueueBufferRef b, const AudioTimeStamp*, UInt32, const AudioStreamPacketDescription*) {
        auto& m = *(MacMic*)me; const size_t at = m.count, n = std::min(m.take.size() - at, (size_t)b->mAudioDataByteSize / 2); std::copy_n((const int16_t*)b->mAudioData, n, m.take.data() + at); m.count = at + n; if (!m.done) AudioQueueEnqueueBuffer(q, b, 0, nullptr);
    }
    AudioQueueRef q = nullptr; std::vector<int16_t> take = std::vector<int16_t>(44100 * 12); std::atomic<size_t> count{0}; std::atomic<bool> done{false};
};
std::unique_ptr<Microphone> Microphone::start() { auto m = std::make_unique<MacMic>(); if (!m->begin()) return nullptr; return m; }
#endif

namespace platform {
static NSString* key(const char* n) { return [@"TapparSAW." stringByAppendingString:[NSString stringWithUTF8String:n]]; }
int setting(const char* n, int def) { id v = [[NSUserDefaults standardUserDefaults] objectForKey:key(n)]; return v ? [v intValue] : def; }
void remember(const char* n, int v) { [[NSUserDefaults standardUserDefaults] setInteger:v forKey:key(n)]; }
int displayHeight() { return (int)NSScreen.mainScreen.visibleFrame.size.height; }
int displayPercent() { return 100; } // macOS scales windows for high-resolution screens itself
uint32_t ticks() { return (uint32_t)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
std::vector<std::string> midiInputs() {
    std::vector<std::string> v;
#ifndef GNUSTEP
    for (ItemCount i = 0, n = MIDIGetNumberOfSources(); i < n; ++i) { CFStringRef s = nullptr; if (MIDIObjectGetStringProperty(MIDIGetSource(i), kMIDIPropertyDisplayName, &s) == 0 && s) { char t[256]; if (CFStringGetCString(s, t, sizeof t, kCFStringEncodingUTF8)) v.push_back(t); CFRelease(s); } }
#endif
    return v;
}
std::vector<std::string> flMidiInputs() { // FL Studio for Mac keeps a copy of its Windows registry in a file
    NSString* f = [NSHomeDirectory() stringByAppendingPathComponent:@"Library/Preferences/Image-Line/reg.xml"]; NSData* d = [NSData dataWithContentsOfFile:f];
    return d && [d length] < (64u << 20) ? engine::flInputs(std::string((const char*)[d bytes], [d length])) : std::vector<std::string>();
}
std::wstring fromHost(const char* text) { NSString* s = [NSString stringWithUTF8String:text]; return wideOf(s ? s : [NSString stringWithCString:text encoding:NSISOLatin1StringEncoding]); }
std::string composed(const std::string& name) { NSString* s = [NSString stringWithUTF8String:name.c_str()]; return s ? u8([s precomposedStringWithCanonicalMapping]) : name; }
std::string documents() { NSArray* a = NSSearchPathForDirectoriesInDomains(NSDocumentDirectory, NSUserDomainMask, YES); return [a count] ? u8([a objectAtIndex:0]) : u8(NSHomeDirectory()); }
void reveal(const std::string& f) { [[NSWorkspace sharedWorkspace] openURL:[NSURL fileURLWithPath:[NSString stringWithUTF8String:f.c_str()]]]; }
void revealFile(const std::string& f) {
#ifdef GNUSTEP
    reveal([[[NSString stringWithUTF8String:f.c_str()] stringByDeletingLastPathComponent] UTF8String]);
#else
    [[NSWorkspace sharedWorkspace] activateFileViewerSelectingURLs:[NSArray arrayWithObject:[NSURL fileURLWithPath:[NSString stringWithUTF8String:f.c_str()]]]];
#endif
}
std::string desktop() { NSArray* a = NSSearchPathForDirectoriesInDomains(NSDesktopDirectory, NSUserDomainMask, YES); return [a count] ? u8([a objectAtIndex:0]) : documents(); }
std::string clipboardText() { NSString* s = [[NSPasteboard generalPasteboard] stringForType:NSPasteboardTypeString]; return s ? u8(s) : ""; }
bool copyText(const std::string& t) { NSPasteboard* p = [NSPasteboard generalPasteboard]; [p declareTypes:[NSArray arrayWithObject:NSPasteboardTypeString] owner:nil]; return [p setString:[NSString stringWithUTF8String:t.c_str()] forType:NSPasteboardTypeString]; }
void beep() { NSBeep(); }
const wchar_t* const kFonts[] = {L"Avenir Next Condensed", L"Helvetica Neue", L"Helvetica", L"DejaVu Sans Condensed", L"Liberation Sans", nullptr};
}
void panelModuleInit(void*) {}
void panelModuleExit(void*) {}
#endif
