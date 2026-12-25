// The small part of the GDI+ drawing interface that Panel.cpp uses, on top of AppKit.
// Only for Objective-C++. Memory is managed by hand: this also builds without ARC.
#pragma once
#import <AppKit/AppKit.h>
#ifndef GNUSTEP
#import <CoreText/CoreText.h>
#endif
#ifndef GNUSTEP // the names Apple uses today; GNUstep still has the older ones this code is written with
#define NSShiftKeyMask NSEventModifierFlagShift
#define NSControlKeyMask NSEventModifierFlagControl
#define NSCommandKeyMask NSEventModifierFlagCommand
#define NSAlternateKeyMask NSEventModifierFlagOption
#define NSLeftMouseDown NSEventTypeLeftMouseDown
#define NSLeftMouseUp NSEventTypeLeftMouseUp
#define NSLeftMouseDragged NSEventTypeLeftMouseDragged
#define NSMouseMoved NSEventTypeMouseMoved
#define NSBorderlessWindowMask NSWindowStyleMaskBorderless
#define NSOnState NSControlStateValueOn
#define NSOffState NSControlStateValueOff
#define NSCenterTextAlignment NSTextAlignmentCenter
#define NSFileHandlingPanelOKButton NSModalResponseOK
#define NSRoundLineJoinStyle NSLineJoinStyleRound
#define NSCompositeSourceOver NSCompositingOperationSourceOver
#define NSPNGFileType NSBitmapImageFileTypePNG
#define NSReturnTextMovement NSTextMovementReturn
#endif
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

typedef float REAL; typedef int INT; typedef unsigned char BYTE;
namespace Gdiplus {
enum { SmoothingModeAntiAlias, PixelOffsetModeHalf, TextRenderingHintAntiAlias, InterpolationModeHighQualityBilinear, WrapModeTileFlipXY, LineJoinRound, UnitPixel, PixelFormat32bppARGB, PixelFormat32bppPARGB, StringFormatFlagsNoWrap };
enum StringAlignment { StringAlignmentNear, StringAlignmentCenter, StringAlignmentFar };
enum { FontStyleRegular = 0, FontStyleBold = 1 };

struct Color {
    BYTE a, r, g, b; Color(int a_, int r_, int g_, int b_) : a((BYTE)a_), r((BYTE)r_), g((BYTE)g_), b((BYTE)b_) {}
    BYTE GetA() const { return a; } BYTE GetR() const { return r; } BYTE GetG() const { return g; } BYTE GetB() const { return b; }
    NSColor* ns() const {
#ifdef GNUSTEP
        return [NSColor colorWithCalibratedRed:r / 255. green:g / 255. blue:b / 255. alpha:a / 255.];
#else
        return [NSColor colorWithSRGBRed:r / 255. green:g / 255. blue:b / 255. alpha:a / 255.];
#endif
    }
};
struct PointF { float X = 0, Y = 0; PointF() = default; PointF(float x, float y) : X(x), Y(y) {} NSPoint ns() const { return NSMakePoint(X, Y); } };
struct RectF { float X = 0, Y = 0, Width = 0, Height = 0; RectF() = default; RectF(float x, float y, float w, float h) : X(x), Y(y), Width(w), Height(h) {} };

struct Brush { virtual ~Brush() = default; virtual void fill(NSBezierPath*) const = 0; };
struct SolidBrush : Brush { Color c; explicit SolidBrush(Color x) : c(x) {} void fill(NSBezierPath* p) const override { [c.ns() set]; [p fill]; } };
struct LinearGradientBrush : Brush {
    PointF p, q; Color c, d; LinearGradientBrush(PointF a, PointF b, Color e, Color f) : p(a), q(b), c(e), d(f) {}
    void fill(NSBezierPath* path) const override {
#ifdef GNUSTEP // its gradients cannot run between two free points, so step through bands
        const NSRect r = [path bounds]; if (r.size.width <= 0 || r.size.height <= 0) return;
        [NSGraphicsContext saveGraphicsState]; [path addClip]; const float dx = q.X - p.X, dy = q.Y - p.Y, len = std::sqrt(dx * dx + dy * dy); const int n = std::clamp((int)len / 4, 8, 120);
        NSAffineTransform* t = [NSAffineTransform transform]; [t translateXBy:p.X yBy:p.Y]; [t rotateByRadians:std::atan2(dy, dx)]; [t concat];
        for (int i = -1; i <= n; ++i) { const float f = std::clamp((i + .5f) / n, 0.f, 1.f); [Color((int)(c.a + (d.a - c.a) * f), (int)(c.r + (d.r - c.r) * f), (int)(c.g + (d.g - c.g) * f), (int)(c.b + (d.b - c.b) * f)).ns() set]; const float x0 = i < 0 ? -3000 : len * i / n, x1 = i == n ? 3000 : len * (i + 1) / n; [NSBezierPath fillRect:NSMakeRect(x0, -3000, x1 - x0, 6000)]; }
        [NSGraphicsContext restoreGraphicsState];
#else
        [NSGraphicsContext saveGraphicsState]; [path addClip];
        NSGradient* g = [[NSGradient alloc] initWithStartingColor:c.ns() endingColor:d.ns()];
        [g drawFromPoint:p.ns() toPoint:q.ns() options:NSGradientDrawsBeforeStartingLocation | NSGradientDrawsAfterEndingLocation]; [g release];
        [NSGraphicsContext restoreGraphicsState];
#endif
    }
};
struct Pen { Color c; float w; bool round = false; Pen(Color x, float y) : c(x), w(y) {} void SetLineJoin(int) { round = true; } void stroke(NSBezierPath* p) const { [c.ns() set]; [p setLineWidth:w]; if (round) [p setLineJoinStyle:NSRoundLineJoinStyle]; [p stroke]; } };

class GraphicsPath {
public:
    GraphicsPath() : p([[NSBezierPath alloc] init]) {} ~GraphicsPath() { [p release]; }
    GraphicsPath(const GraphicsPath&) = delete; GraphicsPath& operator=(const GraphicsPath&) = delete;
    void AddLine(float a, float b, float c, float d) { to(a, b); [p lineToPoint:NSMakePoint(c, d)]; }
    void AddBezier(float a, float b, float c, float d, float e, float f, float g, float h) { to(a, b); [p curveToPoint:NSMakePoint(g, h) controlPoint1:NSMakePoint(c, d) controlPoint2:NSMakePoint(e, f)]; }
    void AddBezier(PointF a, PointF b, PointF c, PointF d) { AddBezier(a.X, a.Y, b.X, b.Y, c.X, c.Y, d.X, d.Y); }
    void AddPolygon(const PointF* v, int n) { for (int i = 0; i < n; ++i) if (i) [p lineToPoint:v[i].ns()]; else [p moveToPoint:v[0].ns()]; [p closePath]; open = false; }
    void CloseFigure() { [p closePath]; open = false; }
    NSBezierPath* ns() const { return p; }
private:
    void to(float x, float y) { if (open) [p lineToPoint:NSMakePoint(x, y)]; else [p moveToPoint:NSMakePoint(x, y)]; open = true; }
    NSBezierPath* p; bool open = false;
};

inline NSString* nsText(const wchar_t* s) { std::string u; for (; *s; ++s) { const uint32_t c = (uint32_t)*s; if (c < 0x80) u += (char)c; else if (c < 0x800) { u += (char)(0xC0 | c >> 6); u += (char)(0x80 | (c & 63)); } else if (c < 0x10000) { u += (char)(0xE0 | c >> 12); u += (char)(0x80 | (c >> 6 & 63)); u += (char)(0x80 | (c & 63)); } else { u += (char)(0xF0 | c >> 18); u += (char)(0x80 | (c >> 12 & 63)); u += (char)(0x80 | (c >> 6 & 63)); u += (char)(0x80 | (c & 63)); } } NSString* r = [NSString stringWithUTF8String:u.c_str()]; return r ? r : @""; }

class FontFamily {
public:
    explicit FontFamily(const wchar_t* n) : name([nsText(n) retain]) {} ~FontFamily() { [name release]; [face release]; }
    FontFamily(const FontFamily& o) : name([o.name retain]), face([o.face retain]), own(o.own) {} FontFamily& operator=(const FontFamily&) = delete;
    FontFamily(const wchar_t* n, const void* data, size_t size) : name([nsText(n) retain]), own(true) { // a font file inside the plugin (1.13)
#ifndef GNUSTEP
        NSData* d = [NSData dataWithBytesNoCopy:(void*)data length:size freeWhenDone:NO]; face = (id)CTFontManagerCreateFontDescriptorFromData((CFDataRef)d);
#else
        (void)data; (void)size; // GNUstep has no such call: the test machine installs the file and it is found by its name
#endif
    }
    bool IsAvailable() const { return make(12, false) != nil; } bool IsStyleAvailable(int) const { return true; }
    static FontFamily* GenericSansSerif() { static FontFamily f(L"Helvetica"); return &f; } FontFamily* Clone() const { return new FontFamily(*this); }
    NSFont* make(float size, bool bold) const {
#ifndef GNUSTEP
        if (face) return [(NSFont*)CTFontCreateWithFontDescriptor((CTFontDescriptorRef)face, size, nullptr) autorelease];
#endif
        if (own) return [NSFont fontWithName:name size:size];
        return [[NSFontManager sharedFontManager] fontWithFamily:name traits:bold ? NSBoldFontMask : 0 weight:bold ? 9 : 6 size:size]; }
private:
    NSString* name; id face = nil; bool own = false;
};
struct Font { NSFont* f; Font(const FontFamily* family, float size, int style, int) { f = family->make(size, style & FontStyleBold); if (!f) f = style & FontStyleBold ? [NSFont boldSystemFontOfSize:size] : [NSFont systemFontOfSize:size]; } };
struct StringFormat { StringAlignment h = StringAlignmentNear, v = StringAlignmentNear; StringFormat() = default; static const StringFormat* GenericTypographic() { static StringFormat f; return &f; } explicit StringFormat(const StringFormat*) {} void SetAlignment(StringAlignment a) { h = a; } void SetLineAlignment(StringAlignment a) { v = a; } void SetFormatFlags(int) {} };
struct ImageAttributes { void SetWrapMode(int) {} };

class Bitmap {
public:
    Bitmap(int w, int h, int) : r([[NSBitmapImageRep alloc] initWithBitmapDataPlanes:nullptr pixelsWide:w pixelsHigh:h bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:w * 4 bitsPerPixel:32]) {}
    ~Bitmap() { [r release]; } Bitmap(const Bitmap&) = delete; Bitmap& operator=(const Bitmap&) = delete;
    int GetWidth() const { return (int)[r pixelsWide]; } int GetHeight() const { return (int)[r pixelsHigh]; }
    void SetPixel(int x, int y, Color c) { unsigned char* p = [r bitmapData] + y * [r bytesPerRow] + x * 4; p[0] = c.r; p[1] = c.g; p[2] = c.b; p[3] = c.a; }
    NSBitmapImageRep* r;
};

class Graphics { // draws into the current, flipped view
public:
    void SetSmoothingMode(int) {} void SetPixelOffsetMode(int) {} void SetTextRenderingHint(int) {} void SetInterpolationMode(int) { [[NSGraphicsContext currentContext] setImageInterpolation:NSImageInterpolationHigh]; }
    void ScaleTransform(float x, float y) { NSAffineTransform* t = [NSAffineTransform transform]; [t scaleXBy:x yBy:y]; [t concat]; }
    void FillRectangle(const Brush* b, float x, float y, float w, float h) { if (w > 0 && h > 0) b->fill([NSBezierPath bezierPathWithRect:NSMakeRect(x, y, w, h)]); }
    void DrawRectangle(const Pen* p, float x, float y, float w, float h) { p->stroke([NSBezierPath bezierPathWithRect:NSMakeRect(x, y, w, h)]); }
    void FillPath(const Brush* b, const GraphicsPath* p) { b->fill(p->ns()); } void DrawPath(const Pen* p, const GraphicsPath* q) { p->stroke(q->ns()); }
    void FillEllipse(const Brush* b, float x, float y, float w, float h) { b->fill([NSBezierPath bezierPathWithOvalInRect:NSMakeRect(x, y, w, h)]); }
    void DrawEllipse(const Pen* p, float x, float y, float w, float h) { p->stroke([NSBezierPath bezierPathWithOvalInRect:NSMakeRect(x, y, w, h)]); }
    void DrawArc(const Pen* p, float x, float y, float w, float, float start, float sweep) { if (sweep <= 0) return; NSBezierPath* q = [NSBezierPath bezierPath]; [q appendBezierPathWithArcWithCenter:NSMakePoint(x + w / 2, y + w / 2) radius:w / 2 startAngle:start endAngle:start + sweep clockwise:NO]; p->stroke(q); }
    void DrawBezier(const Pen* p, PointF a, PointF b, PointF c, PointF d) { GraphicsPath g; g.AddBezier(a, b, c, d); p->stroke(g.ns()); }
    void FillPolygon(const Brush* b, const PointF* v, int n) { GraphicsPath g; g.AddPolygon(v, n); b->fill(g.ns()); }
    void DrawLine(const Pen* p, float a, float b, float c, float d) { NSBezierPath* q = [NSBezierPath bezierPath]; [q moveToPoint:NSMakePoint(a, b)]; [q lineToPoint:NSMakePoint(c, d)]; p->stroke(q); }
    void DrawPolygon(const Pen* p, const PointF* v, int n) { GraphicsPath g; g.AddPolygon(v, n); p->stroke(g.ns()); }
    void DrawLines(const Pen* p, const PointF* v, int n) { NSBezierPath* q = [NSBezierPath bezierPath]; for (int i = 0; i < n; ++i) if (i) [q lineToPoint:v[i].ns()]; else [q moveToPoint:v[0].ns()]; p->stroke(q); }
    void DrawString(const wchar_t* s, int, const Font* f, RectF r, const StringFormat* sf, const SolidBrush* b) {
        NSDictionary* at = [NSDictionary dictionaryWithObjectsAndKeys:f->f, NSFontAttributeName, b->c.ns(), NSForegroundColorAttributeName, nil]; NSString* t = nsText(s); const NSSize z = [t sizeWithAttributes:at];
        const float x = sf->h == StringAlignmentNear ? r.X : sf->h == StringAlignmentFar ? r.X + r.Width - z.width : r.X + (r.Width - z.width) / 2, y = sf->v == StringAlignmentCenter ? r.Y + (r.Height - z.height) / 2 : r.Y;
        [t drawAtPoint:NSMakePoint(x, y) withAttributes:at];
    }
    void DrawImage(const Bitmap* b, RectF d, float, float, float, float, int, const ImageAttributes*) {
        NSImage* i = [[NSImage alloc] initWithSize:NSMakeSize(b->GetWidth(), b->GetHeight())]; [i addRepresentation:b->r];
        [i drawInRect:NSMakeRect(d.X, d.Y, d.Width, d.Height) fromRect:NSZeroRect operation:NSCompositeSourceOver fraction:1 respectFlipped:YES hints:nil]; [i release];
    }
};
} // namespace Gdiplus
