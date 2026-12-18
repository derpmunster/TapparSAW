// The plugin window, shared by every version. Drawing and behaviour live in Panel.cpp,
// operating system details in PlatformWin.cpp and PlatformMac.mm.
#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "../engine/Instrument.h"
#include "Platform.h"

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
    virtual bool insideFL() const { return false; }  // then FL Studio's own MIDI settings say which controller is in use
    virtual bool paramMenu(int, PanelWindow&, int, int) { return false; } // the host's own right-click menu
    // The standalone app (since 1.5.1) has no host, so it puts its audio, MIDI and tempo choices at the top of Settings.
    virtual bool standalone() const { return false; }
    virtual void appMenu(std::vector<MenuItem>&) {}  // ids from 20000
    virtual void appPick(int) {}
    virtual double tempo() const { return 0; }       // what Settings shows and lets you type
    virtual void setTempo(double) {}
};

class Panel {
public:
    static constexpr int W = 1120, H = 672;
    static float scale(); // shared by all windows in this process
    static int width(); static int height(); // in window pixels
    static Panel* create(void* parent, PanelHost& host);
    virtual ~Panel() = default;
    virtual void* window() const = 0;
    virtual void destroy() = 0; // closes the window and deletes the object
};

void panelModuleInit(void* instance); // Windows: the DLL's HINSTANCE. Nothing to do on a Mac
void panelModuleExit(void* instance);
