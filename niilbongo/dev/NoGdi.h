// The drawing calls of ui/MacGdi.h without a screen, for monkey.cpp: nothing is drawn, but every place is looked at. monkey.sh puts this file
// where the window's code looks for MacGdi.h.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <string>
#include <vector>

typedef float REAL; typedef int INT; typedef unsigned char BYTE;
namespace Gdiplus {
inline long drawn = 0, lost = 0; // calls, and those with a coordinate that is no number or far from any window
inline void see(std::initializer_list<float> v) { ++drawn; for (float x : v) if (!(x > -3000 && x < 6000)) { ++lost; return; } }
enum { SmoothingModeAntiAlias, PixelOffsetModeHalf, TextRenderingHintAntiAlias, InterpolationModeHighQualityBilinear, WrapModeTileFlipXY, LineJoinRound, UnitPixel, PixelFormat32bppARGB, PixelFormat32bppPARGB, StringFormatFlagsNoWrap };
enum StringAlignment { StringAlignmentNear, StringAlignmentCenter, StringAlignmentFar };
enum { FontStyleRegular = 0, FontStyleBold = 1 };
struct Color { BYTE a, r, g, b; Color(int a_, int r_, int g_, int b_) : a((BYTE)a_), r((BYTE)r_), g((BYTE)g_), b((BYTE)b_) {} BYTE GetA() const { return a; } BYTE GetR() const { return r; } BYTE GetG() const { return g; } BYTE GetB() const { return b; } };
struct PointF { float X = 0, Y = 0; PointF() = default; PointF(float x, float y) : X(x), Y(y) {} };
struct RectF { float X = 0, Y = 0, Width = 0, Height = 0; RectF() = default; RectF(float x, float y, float w, float h) : X(x), Y(y), Width(w), Height(h) {} };
struct Brush { virtual ~Brush() = default; };
struct SolidBrush : Brush { Color c; explicit SolidBrush(Color x) : c(x) {} };
struct LinearGradientBrush : Brush { LinearGradientBrush(PointF a, PointF b, Color, Color) { see({a.X, a.Y, b.X, b.Y}); } };
struct Pen { Pen(Color, float w) { see({w}); } void SetLineJoin(int) {} };
struct GraphicsPath {
    GraphicsPath() = default; GraphicsPath(const GraphicsPath&) = delete; GraphicsPath& operator=(const GraphicsPath&) = delete;
    void AddLine(float a, float b, float c, float d) { see({a, b, c, d}); }
    void AddBezier(float a, float b, float c, float d, float e, float f, float g, float h) { see({a, b, c, d, e, f, g, h}); }
    void AddBezier(PointF a, PointF b, PointF c, PointF d) { AddBezier(a.X, a.Y, b.X, b.Y, c.X, c.Y, d.X, d.Y); }
    void AddPolygon(const PointF* v, int n) { for (int i = 0; i < n; ++i) see({v[i].X, v[i].Y}); }
    void CloseFigure() {}
};
struct FontFamily {
    explicit FontFamily(const wchar_t*) {} FontFamily(const wchar_t*, const void*, size_t) {}
    bool IsAvailable() const { return true; } bool IsStyleAvailable(int) const { return true; }
    static FontFamily* GenericSansSerif() { static FontFamily f(L""); return &f; } FontFamily* Clone() const { return new FontFamily(*this); }
};
struct Font { float size; int style; Font(const FontFamily*, float z, int st, int) : size(z), style(st) { see({z}); } };
inline void (*textSeen)(const wchar_t*, float size, int style, float room) = nullptr; // told of every text that is drawn, and of the room it has
struct StringFormat { StringFormat() = default; static const StringFormat* GenericTypographic() { static StringFormat f; return &f; } explicit StringFormat(const StringFormat*) {} void SetAlignment(StringAlignment) {} void SetLineAlignment(StringAlignment) {} void SetFormatFlags(int) {} };
struct ImageAttributes { void SetWrapMode(int) {} };
struct Bitmap {
    int w, h; std::vector<Color> dots; Bitmap(int w_, int h_, int) : w(w_), h(h_), dots((size_t)w_ * h_, Color(0, 0, 0, 0)) {}
    int GetWidth() const { return w; } int GetHeight() const { return h; } void SetPixel(int x, int y, Color c) { dots.at((size_t)y * w + x) = c; }
};
struct Graphics {
    void SetSmoothingMode(int) {} void SetPixelOffsetMode(int) {} void SetTextRenderingHint(int) {} void SetInterpolationMode(int) {}
    void ScaleTransform(float x, float y) { see({x, y}); }
    void FillRectangle(const Brush*, float x, float y, float w, float h) { see({x, y, w, h}); } void DrawRectangle(const Pen*, float x, float y, float w, float h) { see({x, y, w, h}); }
    void FillPath(const Brush*, const GraphicsPath*) {} void DrawPath(const Pen*, const GraphicsPath*) {}
    void FillEllipse(const Brush*, float x, float y, float w, float h) { see({x, y, w, h}); } void DrawEllipse(const Pen*, float x, float y, float w, float h) { see({x, y, w, h}); }
    void DrawArc(const Pen*, float x, float y, float w, float h, float start, float sweep) { see({x, y, w, h, start, sweep}); }
    void DrawBezier(const Pen*, PointF a, PointF b, PointF c, PointF d) { see({a.X, a.Y, b.X, b.Y, c.X, c.Y, d.X, d.Y}); }
    void FillPolygon(const Brush*, const PointF* v, int n) { for (int i = 0; i < n; ++i) see({v[i].X, v[i].Y}); } void DrawPolygon(const Pen*, const PointF* v, int n) { FillPolygon(nullptr, v, n); } void DrawLines(const Pen*, const PointF* v, int n) { FillPolygon(nullptr, v, n); }
    void DrawLine(const Pen*, float a, float b, float c, float d) { see({a, b, c, d}); }
    void DrawString(const wchar_t* s, int, const Font* f, RectF r, const StringFormat*, const SolidBrush*) { if (s && textSeen) textSeen(s, f->size, f->style, r.Width); see({r.X, r.Y, r.Width, r.Height, s ? 0.f : 1e9f}); }
    void DrawImage(const Bitmap* b, RectF d, float x, float y, float w, float h, int, const ImageAttributes*) { see({d.X, d.Y, d.Width, d.Height, x, y, w, h, b ? 0.f : 1e9f}); }
};
} // namespace Gdiplus
