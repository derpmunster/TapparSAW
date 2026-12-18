// The plugin window, shared by the FL and VST3 versions. Plain Win32 and GDI+.
#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include "../engine/Instrument.h"

struct PanelHost {
    virtual ~PanelHost() = default;
    virtual engine::Instrument& instrument() = 0;
    virtual void beginEdit(int param) = 0;
    virtual void edit(int param, float norm) = 0;    // must also set the value in the synth
    virtual void endEdit(int param) = 0;
    virtual void stateChanged() = 0;                 // something that is not a parameter changed
    virtual void setMulticore(bool on) = 0;
    virtual void resized(int w, int h) = 0;
    virtual bool usesPitchWheel() const { return false; }
    virtual bool paramMenu(int, HWND, POINT) { return false; } // the host's own right-click menu
};

class Panel {
public:
    static constexpr int W = 1120, H = 672;
    static float scale; // shared by all windows in this process
    static Panel* create(HWND parent, PanelHost& host);
    virtual ~Panel() = default;
    virtual HWND window() const = 0;
    virtual void destroy() = 0; // closes the window and deletes the object
};

void panelModuleInit(HINSTANCE);
void panelModuleExit(HINSTANCE);
