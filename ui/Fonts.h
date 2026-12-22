// One typeface for both plugins on both systems (1.13): IBM Plex Sans Condensed, Medium for words and SemiBold for titles.
// It comes from inside the plugin, so nothing is installed. Where that fails, the system's own fonts take over.
// Include it after <gdiplus.h> or MacGdi.h, and after Platform.h.
#pragma once
#include <memory>
#include "FontData.h"

struct Typeface {
    std::unique_ptr<Gdiplus::FontFamily> words, titles; bool own = false;
    explicit operator bool() const { return words != nullptr; }
    void reset() { words.reset(); titles.reset(); }
    void open() {
#ifdef _WIN32
        // Kept for as long as the process runs: a window may open again, and GDI+ stays up too (PlatformWin.cpp).
        static Gdiplus::PrivateFontCollection* const kept = [] { auto* c = new Gdiplus::PrivateFontCollection; c->AddMemoryFont(kFontMedium, (int)kFontMediumSize); c->AddMemoryFont(kFontSemiBold, (int)kFontSemiBoldSize); return c; }();
        words.reset(new Gdiplus::FontFamily(L"IBM Plex Sans Condensed Medium", kept)); titles.reset(new Gdiplus::FontFamily(L"IBM Plex Sans Condensed SemiBold", kept));
#else
        words.reset(new Gdiplus::FontFamily(L"IBMPlexSansCond-Medium", kFontMedium, kFontMediumSize)); titles.reset(new Gdiplus::FontFamily(L"IBMPlexSansCond-SemiBold", kFontSemiBold, kFontSemiBoldSize));
#endif
        own = words->IsAvailable() && titles->IsAvailable(); if (own) return;
        for (int i = 0; platform::kFonts[i]; ++i) { words.reset(new Gdiplus::FontFamily(platform::kFonts[i])); if (words->IsAvailable()) { titles.reset(words->Clone()); return; } }
        words.reset(Gdiplus::FontFamily::GenericSansSerif()->Clone()); titles.reset(words->Clone());
    }
    const Gdiplus::FontFamily* family(bool title) const { return title ? titles.get() : words.get(); }
    int style(bool title) const { return title && !own && titles->IsStyleAvailable(Gdiplus::FontStyleBold) ? Gdiplus::FontStyleBold : Gdiplus::FontStyleRegular; } // our SemiBold is a font of its own
};
