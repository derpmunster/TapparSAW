// The window's pictures on a Mac, and on GNUstep: see Paint.h. There the system keeps a view's picture itself: it asks for one box around all that is to
// be drawn again, and lets nothing through beside the parts that were asked for. So does this, into a picture of its own.
#import <AppKit/AppKit.h>
#include "Paint.h"
@interface PaintPaper : NSView // something to draw on, top down like the window's own view
@end
@implementation PaintPaper
- (BOOL)isFlipped { return YES; }
@end
struct Pool { NSAutoreleasePool* p = [NSAutoreleasePool new]; ~Pool() { [p release]; } }; // around every step, or the pictures fill the memory
struct Screen {
    NSWindow* top; DrumPanelImpl* p; paint::Hands* hands; TAPPARSAW_VIEW* v; paint::Sheet kept; int seenW = 1 << 20, seenH = 1 << 20; // so much of it can be seen: AppKit asks for no more
#ifdef GNUSTEP
    NSWindow* under = nil; PaintPaper* on = nil;
    void surface(int w, int h) { [under close]; [on release]; under = nil; on = nil; if (!w) return; under = [[NSWindow alloc] initWithContentRect:NSMakeRect(0, 0, w, h) styleMask:NSBorderlessWindowMask backing:NSBackingStoreBuffered defer:NO]; [under setReleasedWhenClosed:YES]; on = [[PaintPaper alloc] initWithFrame:NSMakeRect(0, 0, w, h)]; [under setContentView:on]; }
    NSBitmapImageRep* drawn(NSRect box, NSPoint& from) { [on lockFocus]; [NSGraphicsContext saveGraphicsState]; NSRectClip(box); [v drawRect:box]; [NSGraphicsContext restoreGraphicsState]; NSBitmapImageRep* r = [[[NSBitmapImageRep alloc] initWithFocusedViewRect:box] autorelease]; [on unlockFocus]; from = box.origin; return r; }
#else
    NSBitmapImageRep* on = nil;
    void surface(int w, int h) { [on release]; on = w ? [[NSBitmapImageRep alloc] initWithBitmapDataPlanes:nullptr pixelsWide:w pixelsHigh:h bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:0 bitsPerPixel:0] : nil; }
    NSBitmapImageRep* drawn(NSRect box, NSPoint& from) {
        CGContextRef cg = [[NSGraphicsContext graphicsContextWithBitmapImageRep:on] CGContext]; CGContextSaveGState(cg); CGContextTranslateCTM(cg, 0, kept.h); CGContextScaleCTM(cg, 1, -1);
        [NSGraphicsContext saveGraphicsState]; [NSGraphicsContext setCurrentContext:[NSGraphicsContext graphicsContextWithCGContext:cg flipped:YES]]; NSRectClip(box); [v drawRect:box]; [NSGraphicsContext restoreGraphicsState]; CGContextRestoreGState(cg); from = NSMakePoint(0, 0); return on;
    }
#endif
    explicit Screen(DrumHost& h) {
        Pool pool; top = [[NSWindow alloc] initWithContentRect:NSMakeRect(0, 0, DrumPanel::W * 2, DrumPanel::H * 2) styleMask:NSBorderlessWindowMask backing:NSBackingStoreBuffered defer:YES]; [top setReleasedWhenClosed:YES];
        p = (DrumPanelImpl*)DrumPanel::create([top contentView], h); v = (TAPPARSAW_VIEW*)p->window(); [v->timer invalidate]; v->timer = nil; auto over = std::make_unique<paint::Hands>(std::move(p->win)); hands = over.get(); p->win = std::move(over); }
    ~Screen() { Pool pool; p->destroy(); surface(0, 0); [top close]; }
    void tick() { Pool pool; paint::now += 33; [v tick:nil]; paint(); }
    void uncover(const Area& a) { std::vector<Area> rest; rest.swap(hands->asked); hands->asked.push_back(a); paint(); hands->asked.insert(hands->asked.end(), rest.begin(), rest.end()); } // what the window asked for before is asked for later
    void show(int wide, int high) { const int w = DrumPanel::width(), h = DrumPanel::height(); if (wide > seenW) hands->asked.push_back({seenW, 0, w, h}); if (high > seenH) hands->asked.push_back({0, seenH, w, h}); seenW = wide; seenH = high; paint(); }
    void anew() { hands->asked.assign(1, {0, 0, 1 << 20, 1 << 20}); paint(); }
    void paint() {
        Pool pool; const int w = DrumPanel::width(), h = DrumPanel::height(); if (kept.w != w || kept.h != h) { kept.w = w; kept.h = h; kept.px.assign((size_t)w * h * 3, 0); surface(w, h); hands->asked.assign(1, {0, 0, w, h}); }
        std::vector<Area> now; now.swap(hands->asked); if (now.empty()) return; int x1 = w, y1 = h, x2 = 0, y2 = 0; for (Area& a : now) { const int r = std::min({w, seenW, a.x + a.w}), b = std::min({h, seenH, a.y + a.h}); a.x = std::max(0, a.x); a.y = std::max(0, a.y); a.w = r - a.x; a.h = b - a.y; if (a.w > 0 && a.h > 0) { x1 = std::min(x1, a.x); y1 = std::min(y1, a.y); x2 = std::max(x2, r); y2 = std::max(y2, b); } }
        if (x2 <= x1 || y2 <= y1) return; NSPoint from; NSBitmapImageRep* r = drawn(NSMakeRect(x1, y1, x2 - x1, y2 - y1), from); const int size = (int)([r bitsPerPixel] / 8), row = (int)[r bytesPerRow], wide = (int)[r pixelsWide], high = (int)[r pixelsHigh]; const unsigned char* d = [r bitmapData];
        for (const Area& a : now) for (int y = a.y; y < a.y + a.h; ++y) for (int x = a.x; x < a.x + a.w; ++x) { const int i = x - (int)from.x, j = y - (int)from.y; if (i < wide && j < high) std::memcpy(&kept.px[((size_t)y * w + x) * 3], d + (size_t)j * row + (size_t)i * size, 3); }
    }
    paint::Sheet look() { return kept; }
    void down(float x, float y, bool shift, bool ctrl, bool twice) { Pool pool; p->onDown(x, y, shift, ctrl, twice); } void up() { Pool pool; p->onUp(false); }
    void move(float x, float y, bool shift) { Pool pool; p->onMove(x, y, shift); } void leave() { Pool pool; p->onLeave(); } void right(float x, float y) { Pool pool; p->onRight(x, y); }
    void wheel(float x, float y, float n, bool shift) { Pool pool; p->onWheel(x, y, n, shift); } void typed(bool yes) { Pool pool; p->onTyped(yes); }
};
static void fault(NSException* e) { std::printf("FAIL  %s: %s\n", [[e name] UTF8String], [[e reason] UTF8String]); std::fflush(stdout); std::_Exit(4); } // GNUstep would show a panel and wait for a click
int main(int argc, char** argv) { Pool pool; [NSApplication sharedApplication]; NSSetUncaughtExceptionHandler(fault); return paint::run<Screen>(argc, argv); }
