// The drawing calls of ui/MacGdi.h without a screen, for PanelFuzz.cpp: they draw nothing and only check that every number they get is one.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cwchar>
#include <string>
#include <vector>
typedef float REAL; typedef int INT; typedef unsigned char BYTE;
namespace Gdiplus {
inline long drawn = 0;
inline void sane(const char* what, std::initializer_list<float> v) { ++drawn; for (float x : v) if (!std::isfinite(x) || std::fabs(x) > 1e6f) { printf("FAIL  %s is drawn at %g\n", what, x); fflush(stdout); abort(); } }
enum { SmoothingModeAntiAlias, PixelOffsetModeHalf, TextRenderingHintAntiAlias, InterpolationModeHighQualityBilinear, WrapModeTileFlipXY, LineJoinRound, UnitPixel, PixelFormat32bppARGB, PixelFormat32bppPARGB, StringFormatFlagsNoWrap };
enum StringAlignment { StringAlignmentNear, StringAlignmentCenter, StringAlignmentFar };
enum { FontStyleRegular = 0, FontStyleBold = 1 };
struct Color { BYTE a, r, g, b; Color(int a_, int r_, int g_, int b_) : a((BYTE)a_), r((BYTE)r_), g((BYTE)g_), b((BYTE)b_) {} BYTE GetR() const { return r; } BYTE GetG() const { return g; } BYTE GetB() const { return b; } };
struct PointF { float X = 0, Y = 0; PointF() = default; PointF(float x, float y) : X(x), Y(y) {} };
struct RectF { float X = 0, Y = 0, Width = 0, Height = 0; RectF() = default; RectF(float x, float y, float w, float h) : X(x), Y(y), Width(w), Height(h) {} };
struct Brush { virtual ~Brush() = default; };
struct SolidBrush : Brush { Color c; explicit SolidBrush(Color x) : c(x) {} };
struct LinearGradientBrush : Brush { LinearGradientBrush(PointF a, PointF b, Color, Color) { sane("a gradient", {a.X, a.Y, b.X, b.Y}); } };
struct Pen { Pen(Color, float w) { sane("a pen", {w}); } void SetLineJoin(int) {} };
class GraphicsPath {
public:
    GraphicsPath() = default; GraphicsPath(const GraphicsPath&) = delete;
    void AddLine(float a, float b, float c, float d) { sane("a line of a path", {a, b, c, d}); }
    void AddBezier(float a, float b, float c, float d, float e, float f, float g, float h) { sane("a curve of a path", {a, b, c, d, e, f, g, h}); }
    void AddBezier(PointF a, PointF b, PointF c, PointF d) { AddBezier(a.X, a.Y, b.X, b.Y, c.X, c.Y, d.X, d.Y); }
    void AddPolygon(const PointF* v, int n) { for (int i = 0; i < n; ++i) sane("a corner of a path", {v[i].X, v[i].Y}); }
    void CloseFigure() {}
};
class FontFamily {
public:
    explicit FontFamily(const wchar_t*) {} FontFamily(const wchar_t*, const void*, size_t) {}
    bool IsAvailable() const { return true; } bool IsStyleAvailable(int) const { return true; }
    static FontFamily* GenericSansSerif() { static FontFamily f(L""); return &f; } FontFamily* Clone() const { return new FontFamily(*this); }
};
struct Font { Font(const FontFamily* f, float size, int, int) { if (!f) abort(); sane("a font", {size}); } };
struct StringFormat { StringFormat() = default; static const StringFormat* GenericTypographic() { static StringFormat f; return &f; } explicit StringFormat(const StringFormat*) {} void SetAlignment(StringAlignment) {} void SetLineAlignment(StringAlignment) {} void SetFormatFlags(int) {} };
struct ImageAttributes { void SetWrapMode(int) {} };
class Bitmap {
public:
    Bitmap(int w, int h, int) : w_(w), h_(h), p(size_t(w) * h) {} int GetWidth() const { return w_; } int GetHeight() const { return h_; }
    void SetPixel(int x, int y, Color c) { if (x < 0 || y < 0 || x >= w_ || y >= h_) { printf("FAIL  a pixel outside its picture\n"); fflush(stdout); abort(); } p[size_t(y) * w_ + x] = c.r; }
private: int w_, h_; std::vector<BYTE> p;
};
class Graphics {
public:
    void SetSmoothingMode(int) {} void SetPixelOffsetMode(int) {} void SetTextRenderingHint(int) {} void SetInterpolationMode(int) {}
    void ScaleTransform(float x, float y) { sane("the scale", {x, y}); }
    void FillRectangle(const Brush*, float x, float y, float w, float h) { sane("a rectangle", {x, y, w, h}); } void DrawRectangle(const Pen*, float x, float y, float w, float h) { sane("a frame", {x, y, w, h}); }
    void FillPath(const Brush*, const GraphicsPath*) {} void DrawPath(const Pen*, const GraphicsPath*) {}
    void FillEllipse(const Brush*, float x, float y, float w, float h) { sane("a circle", {x, y, w, h}); } void DrawEllipse(const Pen*, float x, float y, float w, float h) { sane("a ring", {x, y, w, h}); }
    void DrawArc(const Pen*, float x, float y, float w, float h, float start, float sweep) { sane("an arc", {x, y, w, h, start, sweep}); }
    void DrawBezier(const Pen*, PointF a, PointF b, PointF c, PointF d) { sane("a curve", {a.X, a.Y, b.X, b.Y, c.X, c.Y, d.X, d.Y}); }
    void FillPolygon(const Brush*, const PointF* v, int n) { for (int i = 0; i < n; ++i) sane("a shape", {v[i].X, v[i].Y}); } void DrawPolygon(const Pen*, const PointF* v, int n) { FillPolygon(nullptr, v, n); }
    void DrawLine(const Pen*, float a, float b, float c, float d) { sane("a line", {a, b, c, d}); }
    void DrawLines(const Pen*, const PointF* v, int n) { for (int i = 0; i < n; ++i) sane("a drawing", {v[i].X, v[i].Y}); }
    void DrawString(const wchar_t* s, int, const Font*, RectF r, const StringFormat*, const SolidBrush*) { sane("a word", {r.X, r.Y, r.Width, r.Height}); letters += std::wcslen(s); }
    void DrawImage(const Bitmap*, RectF d, float, float, float, float, int, const ImageAttributes*) { sane("a picture", {d.X, d.Y, d.Width, d.Height}); }
    size_t letters = 0;
};
} // namespace Gdiplus
