// What the panel needs from the operating system. PlatformWin.cpp and PlatformMac.mm provide it.
#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace Gdiplus { class Graphics; }

struct MenuItem {
    int id = 0; std::wstring text; bool checked = false, grayed = false, separator = false, newColumn = false; std::vector<MenuItem> sub;
    static MenuItem line() { MenuItem m; m.separator = true; return m; }
};

// The panel, as the window sees it. Coordinates are window pixels (points on a Mac).
struct Area { int x = 0, y = 0, w = 0, h = 0; }; // window pixels

struct PanelEvents {
    virtual ~PanelEvents() = default;
    // Draws what changed into a picture that is kept between calls. `fresh`: the picture is new, so all of it. Returns what it drew.
    virtual std::vector<Area> onPaint(Gdiplus::Graphics&, bool fresh) = 0;
    virtual void onPaintPart(Gdiplus::Graphics&, const Area& part) = 0; // for a system that keeps the picture itself: draws what is in this part, and nothing outside it counts as drawn (1.17)
    virtual void onTimer() = 0;
    virtual void onDown(float x, float y, bool shift, bool ctrl, bool twice) = 0;
    virtual void onMove(float x, float y, bool fine) = 0; // fine: Shift or Ctrl is held, on a Mac Shift or Command (Ctrl since 1.17, FL Studio's own key for it)
    virtual void onUp(bool lost = false) = 0; // lost: the button is still down, but something else has taken the mouse
    virtual bool onReset(float x, float y) = 0; // Alt and a click (Option on a Mac) or the middle button, FL Studio's ways to set a control back (1.17). False: nothing there that has a value
    virtual void onLeave() = 0;
    virtual void onRight(float x, float y) = 0;
    virtual void onWheel(float x, float y, float steps, bool fine) = 0;
    virtual void onDrop(const std::string& path) = 0;
    virtual void onTyped(bool accepted) = 0;
    enum SearchKey { Up = 1, Down, Enter, Escape, PageUp, PageDown };
    virtual void onSearchKey(int) {} // a key the search box does not use itself
};

struct PanelWindow {
    enum Cursor { Arrow, Hand, Cross, Sides, Move }; // Sides: drag left or right. Move: drag anywhere
    virtual ~PanelWindow() = default; // closes it
    virtual void* native() const = 0; // HWND or NSView*
    virtual void redraw() = 0;
    virtual void redrawArea(const Area&) { redraw(); } // only this part changed
    virtual void capture(bool on) = 0;
    virtual void cursor(Cursor) = 0;
    virtual void resize(int w, int h) = 0;
    virtual int popup(const std::vector<MenuItem>&, int x, int y) = 0; // the chosen id, or 0
    virtual void fieldColours(uint32_t words, uint32_t ground) { (void)words; (void)ground; } // 0xRRGGBB, for the two boxes below: set before they open; the panel then draws their frame itself (1.13)
    virtual void typeStart(const std::wstring& text, int x, int y, int w, int h) = 0;
    virtual std::wstring typeEnd() = 0;                                // closes the box
    // A search box that stays while the window is used around it. Its text is read whenever wanted; the keys for moving go to onSearchKey.
    virtual void searchStart(const std::wstring& text, int x, int y, int w, int h) = 0;
    virtual std::wstring searchText() const = 0;
    virtual void searchFocus() = 0;
    virtual void searchEnd() = 0;
    virtual std::string askOpen(const std::vector<std::string>& extensions) = 0; // "" when cancelled
    virtual std::string askSave(const std::string& folder, const std::string& name, const std::string& extension) = 0;
    virtual void message(const wchar_t* text) = 0;
    virtual void dragFile(const std::string& path) { (void)path; } // lets the user drag this file out of the window, into the host or a folder

    static std::unique_ptr<PanelWindow> open(void* parent, int w, int h, PanelEvents&);
};

struct Microphone { // 44.1 kHz mono, up to 12 seconds
    virtual ~Microphone() = default;
    virtual size_t recorded() const = 0;
    virtual const int16_t* data() const = 0;
    virtual bool full() const = 0;
    virtual void stop() = 0;
    static std::unique_ptr<Microphone> start(); // null when there is none
};

namespace platform {
int setting(const char* name, int otherwise);
void remember(const char* name, int value);
int displayPercent();
uint32_t ticks(); // ms
std::string documents();
void reveal(const std::string& folder);
void revealFile(const std::string& file); // shows the file, selected, in Explorer or the Finder
std::string desktop();
std::string clipboardText();             // UTF-8, "" when there is no text
bool copyText(const std::string& text);
std::vector<std::string> midiInputs();   // names of the connected MIDI devices
std::vector<std::string> flMidiInputs(); // those switched on in FL Studio's MIDI settings; empty without FL Studio
void beep();
extern const wchar_t* const kFonts[]; // in order of preference, null-terminated
}
