#pragma once
// What the two tests of the Mac's window share (MacPanelTest.mm, ../dev/fuzz/PaintFuzz.mm): a host, a mouse wheel, and the window drawn in parts as AppKit lets it. Runs on macOS and on GNUstep.
#import <AppKit/AppKit.h>
#import <objc/runtime.h>
#include <unistd.h>
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <memory>
#include <string>
#include <thread>
#include <vector>
#include "../engine/Files.h"
#include "../engine/PresetFile.h"
#include "../ui/MacGdi.h"
#include "../ui/Panel.h"
using namespace engine;
struct Host : PanelHost { Instrument ins; int edits = 0, dirty = 0, played = -1; void playNote(int n, float vel) override { played = vel > 0 ? n : -1; } Instrument& instrument() override { return ins; } void beginEdit(int) override {} void edit(int p, float n) override { ins.synth.set(p, n); ++edits; } void endEdit(int) override {} void stateChanged() override { ++dirty; } void setMulticore(bool on) override { ins.synth.setMulticore(on); } void resized(int, int) override {} bool usesPitchWheel() const override { return true; } };
static const int slow = std::getenv("SAW_SLOW") ? std::max(1, std::atoi(std::getenv("SAW_SLOW"))) : 1; // only for dev/walls.sh, where everything takes many times as long
static void pump(double s) { [[NSRunLoop currentRunLoop] runUntilDate:[NSDate dateWithTimeIntervalSinceNow:s * slow]]; }
@interface Wheel : NSObject { @public NSPoint at; CGFloat dy, dx; NSUInteger held, rolls; BOOL soft, natural; } // an event that nobody can make without a mouse: only what the window asks of it
@end
@implementation Wheel
- (NSPoint)locationInWindow { return at; }
- (CGFloat)deltaY { return dy; }
- (CGFloat)scrollingDeltaY { return dy; }
- (CGFloat)deltaX { return dx; }
- (CGFloat)scrollingDeltaX { return dx; }
- (BOOL)hasPreciseScrollingDeltas { return soft; }
- (BOOL)isDirectionInvertedFromDevice { return natural; } // the Mac's "natural" scrolling, on from the start: it turns every number round
- (NSUInteger)modifierFlags { return held; }
- (NSUInteger)momentumPhase { return rolls; }
- (NSInteger)buttonNumber { return 2; } // as a press of the middle button
@end
@interface Paper : NSView // something else to draw on, top down like the window's own view
@end
@implementation Paper
- (BOOL)isFlipped { return YES; }
@end
struct Sheet { // a picture that is kept from one drawing to the next, as AppKit keeps a view's: three bytes for each pixel
    const int W, H; std::vector<unsigned char> px; int box[4] = {}, single = 0;
    explicit Sheet(NSView* v) : W((int)[v bounds].size.width), H((int)[v bounds].size.height), px((size_t)W * H * 3) {}
    // How many squares of two by two pixels are not the other's (`box`: from where to where), -1 if the pictures can't be compared. A single row or column (`single`: all pixels that differ) is a letter's soft edge, which
    // GNUstep cuts when only a part is drawn, and a picture that is scaled again in part may be rounded otherwise: nobody sees either
    int apart(const Sheet& o) {
        if (W != o.W || H != o.H) return -1; int n = 0; single = 0; box[0] = W; box[1] = H; box[2] = box[3] = -1; std::vector<char> above(W), here(W);
        for (int y = 0; y < H; ++y, above.swap(here)) {
            const unsigned char *p = &px[(size_t)y * W * 3], *q = &o.px[(size_t)y * W * 3]; std::fill(here.begin(), here.end(), 0); if (!std::memcmp(p, q, (size_t)W * 3)) continue;
            for (int x = 0; x < W; ++x) {
                int far = 0; for (int k = 0; k < 3; ++k) far = std::max(far, std::abs(p[x * 3 + k] - q[x * 3 + k])); if (far <= 6) continue; here[x] = 1; ++single;
                if (x && here[x - 1] && above[x] && above[x - 1]) { ++n; box[0] = std::min(box[0], x - 1); box[1] = std::min(box[1], y - 1); box[2] = std::max(box[2], x); box[3] = std::max(box[3], y); }
            }
        }
        return n;
    }
    void save(const std::string& to) const {
        NSBitmapImageRep* r = [[[NSBitmapImageRep alloc] initWithBitmapDataPlanes:nullptr pixelsWide:W pixelsHigh:H bitsPerSample:8 samplesPerPixel:3 hasAlpha:NO isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:W * 3 bitsPerPixel:24] autorelease];
        std::memcpy([r bitmapData], px.data(), px.size()); [[r representationUsingType:NSPNGFileType properties:[NSDictionary dictionary]] writeToFile:[NSString stringWithUTF8String:to.c_str()] atomically:YES];
    }
};
// As long as this lives, what the window asks AppKit to draw again is noted, and drawn when the test says so: with one call for the box around all of it, and nothing gets through beside the parts, as AppKit does it.
struct Parts {
    inline static std::vector<NSRect> asked; inline static id mine = nil; NSView* v; IMP was[2]; int W = 0, H = 0; // of what is drawn on first
#ifdef GNUSTEP
    NSWindow* w = nil; Paper* on = nil;
    void surface() { [w close]; [on release]; w = nil; on = nil; if (!W) return; w = [[NSWindow alloc] initWithContentRect:NSMakeRect(0, 0, W, H) styleMask:NSBorderlessWindowMask backing:NSBackingStoreBuffered defer:NO]; [w setReleasedWhenClosed:YES]; on = [[Paper alloc] initWithFrame:NSMakeRect(0, 0, W, H)]; [w setContentView:on]; }
    NSBitmapImageRep* drawn(NSRect box, NSPoint& from) { [on lockFocus]; [NSGraphicsContext saveGraphicsState]; NSRectClip(box); [v drawRect:box]; [NSGraphicsContext restoreGraphicsState]; NSBitmapImageRep* r = [[[NSBitmapImageRep alloc] initWithFocusedViewRect:box] autorelease]; [on unlockFocus]; from = box.origin; return r; }
#else
    NSBitmapImageRep* rep = nil;
    void surface() { [rep release]; rep = W ? [[NSBitmapImageRep alloc] initWithBitmapDataPlanes:nullptr pixelsWide:W pixelsHigh:H bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:0 bitsPerPixel:0] : nil; }
    NSBitmapImageRep* drawn(NSRect box, NSPoint& from) {
        CGContextRef cg = [[NSGraphicsContext graphicsContextWithBitmapImageRep:rep] CGContext]; CGContextSaveGState(cg); CGContextTranslateCTM(cg, 0, H); CGContextScaleCTM(cg, 1, -1);
        [NSGraphicsContext saveGraphicsState]; [NSGraphicsContext setCurrentContext:[NSGraphicsContext graphicsContextWithCGContext:cg flipped:YES]]; NSRectClip(box); [v drawRect:box]; [NSGraphicsContext restoreGraphicsState]; CGContextRestoreGState(cg); from = NSMakePoint(0, 0); return rep;
    }
#endif
    static void part(id me, SEL, NSRect r) { if (me == mine && !NSIsEmptyRect(r)) asked.push_back(r); }
    static void whole(id me, SEL, BOOL) { if (me == mine) all(); }
    static void all() { asked.assign(1, [(NSView*)mine bounds]); }
    void put(IMP one, IMP every) { const SEL s[2] = {@selector(setNeedsDisplayInRect:), @selector(setNeedsDisplay:)}; const IMP to[2] = {one, every}; for (int k = 0; k < 2; ++k) { Method m = class_getInstanceMethod([v class], s[k]); was[k] = method_getImplementation(m); class_replaceMethod([v class], s[k], to[k], method_getTypeEncoding(m)); } } // for our own view's class alone
    explicit Parts(NSView* view) : v(view) { mine = v; asked.clear(); put((IMP)part, (IMP)whole); }
    ~Parts() { const IMP a = was[0], b = was[1]; put(a, b); mine = nil; asked.clear(); W = 0; surface(); }
    void paint(Sheet& to) {
        const NSRect full = [v bounds]; if (W != (int)full.size.width || H != (int)full.size.height) { W = (int)full.size.width; H = (int)full.size.height; surface(); }
        if (asked.empty() || to.W != W || to.H != H) return; std::vector<NSRect> now; now.swap(asked); NSRect box = now[0]; for (auto& r : now) box = NSUnionRect(box, r); box = NSIntersectionRect(box, full);
        NSPoint from; NSBitmapImageRep* r = drawn(box, from); const int size = (int)([r bitsPerPixel] / 8), row = (int)[r bytesPerRow], wide = (int)[r pixelsWide], high = (int)[r pixelsHigh]; const unsigned char* d = [r bitmapData];
        for (auto& a : now) for (int y = std::max(0, (int)a.origin.y); y < std::min((double)H, a.origin.y + a.size.height); ++y) for (int x = std::max(0, (int)a.origin.x); x < std::min((double)W, a.origin.x + a.size.width); ++x) { const int i = x - (int)from.x, j = y - (int)from.y; if (i < wide && j < high) std::memcpy(&to.px[((size_t)y * W + x) * 3], d + (size_t)j * row + i * size, 3); }
    }
    void tick(Sheet& to) { [v performSelector:@selector(tick:) withObject:nil]; paint(to); } // the window's own clock, thirty times a second
    void fresh(Sheet& to) { all(); paint(to); }
};
