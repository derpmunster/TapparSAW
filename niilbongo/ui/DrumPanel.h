// NiilBongo's window, shared by every version. Drawing and behaviour live in DrumPanel.cpp; the operating system
// details are TapparSAW's (ui/PlatformWin.cpp, ui/PlatformMac.mm), built under NiilBongo's name.
#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "../../ui/Platform.h"
#include "../engine/Drums.h"

struct DrumHost {
    virtual ~DrumHost() = default;
    virtual nb::Drums& drums() = 0;
    virtual void beginEdit(int param) { (void)param; }
    virtual void edit(int param, float norm) = 0;   // must also set the value in the drums
    virtual void endEdit(int param) { (void)param; }
    virtual void stateChanged() = 0;                // something that is not a parameter changed
    virtual void kitChanged() {}                    // another kit: every parameter may have moved
    virtual void resized(int w, int h) = 0;
    virtual bool insideFL() const { return false; } // then outputs are mixer tracks counted from the channel's own, and C5 is note 60
    virtual bool paramMenu(int, PanelWindow&, int, int) { return false; } // the host's own right-click menu
    virtual bool toPianoRoll() { return false; } // FL: puts the chosen groove into the piano roll of this channel
    virtual int outputs() const { return nb::kOutputs; } // pairs a pad can be sent to, the main pair included
    // The standalone app has no host, so it puts its audio and MIDI choices at the top of the menu.
    virtual bool standalone() const { return false; }
    virtual void appMenu(std::vector<MenuItem>&) {} // ids from 20000
    virtual void appPick(int) {}
};

class DrumPanel {
public:
    static constexpr int W = 1040, H = 708;
    static float scale();
    static int width(); static int height();
    static DrumPanel* create(void* parent, DrumHost& host);
    virtual ~DrumPanel() = default;
    virtual void* window() const = 0;
    virtual void destroy() = 0; // closes the window and deletes the object
};

void panelModuleInit(void* instance); // Windows: the module's HINSTANCE. Nothing to do on a Mac
void panelModuleExit(void* instance);
